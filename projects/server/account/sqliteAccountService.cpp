#include "server/account/sqliteAccountService.hpp"

#include <sqlite3.h>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <string>
#include <utility>
#include <vector>

namespace chatroom
{
    namespace
    {
        /*
         * 负责人：permanent
         * 功能：
         *   1. 定义密码哈希的算法参数和存储格式
         *   2. 定义常量时间比较和内存清理辅助函数
         * 参数：
         *   无
         * 返回值：
         *   无
         */
        const size_t KSaltBytes = 16;
        const size_t KHashBytes = 32;
        const unsigned long KPasswordIterations = 120000;
        const unsigned long KMinPasswordIterations = 10000;
        const unsigned long KMaxPasswordIterations = 1000000;
        const char *const KPasswordHashPrefix = "PBKDF2-SHA256$";

#ifndef SQLITE_CONSTRAINT_PRIMARYKEY
#define SQLITE_CONSTRAINT_PRIMARYKEY (SQLITE_CONSTRAINT | (6 << 8))
#endif
#ifndef SQLITE_CONSTRAINT_UNIQUE
#define SQLITE_CONSTRAINT_UNIQUE (SQLITE_CONSTRAINT | (8 << 8))
#endif

        /*
         * 负责人：permanent
         * 功能：
         *   1. 循环右移 32 位无符号整数
         * 参数：
         *   value 待移位数值
         *   bits 移位位数
         * 返回值：
         *   移位后的数值
         */
        uint32_t rotate_right(uint32_t value, uint32_t bits)
        {
            return (value >> bits) | (value << (32 - bits));
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 按大端字节序读取 32 位无符号整数
         * 参数：
         *   data 至少包含 4 字节的数据地址
         * 返回值：
         *   读取到的数值
         */
        uint32_t read_be32(const unsigned char *data)
        {
            return (static_cast<uint32_t>(data[0]) << 24) |
                   (static_cast<uint32_t>(data[1]) << 16) |
                   (static_cast<uint32_t>(data[2]) << 8) |
                   static_cast<uint32_t>(data[3]);
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 按大端字节序写入 32 位无符号整数
         * 参数：
         *   data 至少包含 4 字节的输出地址
         *   value 待写入数值
         * 返回值：
         *   无
         */
        void write_be32(unsigned char *data, uint32_t value)
        {
            data[0] = static_cast<unsigned char>((value >> 24) & 0xFF);
            data[1] = static_cast<unsigned char>((value >> 16) & 0xFF);
            data[2] = static_cast<unsigned char>((value >> 8) & 0xFF);
            data[3] = static_cast<unsigned char>(value & 0xFF);
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 保存 SHA256 计算过程中的状态
         * 参数：
         *   无
         * 返回值：
         *   无
         */
        struct Sha256Context
        {
            uint32_t state[8];
            uint64_t bit_length;
            unsigned char data[64];
            size_t data_length;
        };

        /*
         * 负责人：permanent
         * 功能：
         *   1. 对 SHA256 的一个 64 字节数据块进行压缩
         * 参数：
         *   context 当前哈希上下文
         *   block 待处理的 64 字节数据块
         * 返回值：
         *   无
         */
        void sha256_transform(Sha256Context *context, const unsigned char *block)
        {
            static const uint32_t round_constants[64] = {
                0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
                0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
                0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
                0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
                0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
                0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
                0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
                0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
                0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
                0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
                0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
                0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
                0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
                0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
                0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
                0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
            };
            uint32_t words[64];
            uint32_t a;
            uint32_t b;
            uint32_t c;
            uint32_t d;
            uint32_t e;
            uint32_t f;
            uint32_t g;
            uint32_t h;
            uint32_t s0;
            uint32_t s1;
            uint32_t choice;
            uint32_t majority;
            uint32_t temp1;
            uint32_t temp2;
            size_t i;

            for (i = 0; i < 16; ++i)
            {
                words[i] = read_be32(block + i * 4);
            }
            for (i = 16; i < 64; ++i)
            {
                s0 = rotate_right(words[i - 15], 7) ^
                     rotate_right(words[i - 15], 18) ^
                     (words[i - 15] >> 3);
                s1 = rotate_right(words[i - 2], 17) ^
                     rotate_right(words[i - 2], 19) ^
                     (words[i - 2] >> 10);
                words[i] = words[i - 16] + s0 + words[i - 7] + s1;
            }

            a = context->state[0];
            b = context->state[1];
            c = context->state[2];
            d = context->state[3];
            e = context->state[4];
            f = context->state[5];
            g = context->state[6];
            h = context->state[7];

            for (i = 0; i < 64; ++i)
            {
                s1 = rotate_right(e, 6) ^ rotate_right(e, 11) ^
                     rotate_right(e, 25);
                choice = (e & f) ^ ((~e) & g);
                temp1 = h + s1 + choice + round_constants[i] + words[i];
                s0 = rotate_right(a, 2) ^ rotate_right(a, 13) ^
                     rotate_right(a, 22);
                majority = (a & b) ^ (a & c) ^ (b & c);
                temp2 = s0 + majority;

                h = g;
                g = f;
                f = e;
                e = d + temp1;
                d = c;
                c = b;
                b = a;
                a = temp1 + temp2;
            }

            context->state[0] += a;
            context->state[1] += b;
            context->state[2] += c;
            context->state[3] += d;
            context->state[4] += e;
            context->state[5] += f;
            context->state[6] += g;
            context->state[7] += h;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 初始化 SHA256 上下文
         * 参数：
         *   context 待初始化的上下文
         * 返回值：
         *   无
         */
        void sha256_init(Sha256Context *context)
        {
            context->state[0] = 0x6a09e667;
            context->state[1] = 0xbb67ae85;
            context->state[2] = 0x3c6ef372;
            context->state[3] = 0xa54ff53a;
            context->state[4] = 0x510e527f;
            context->state[5] = 0x9b05688c;
            context->state[6] = 0x1f83d9ab;
            context->state[7] = 0x5be0cd19;
            context->bit_length = 0;
            context->data_length = 0;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 向 SHA256 上下文追加数据
         * 参数：
         *   context 当前哈希上下文
         *   data 待追加的数据
         *   length 数据字节数
         * 返回值：
         *   无
         */
        void sha256_update(Sha256Context *context,
                           const unsigned char *data,
                           size_t length)
        {
            size_t i;

            for (i = 0; i < length; ++i)
            {
                context->data[context->data_length] = data[i];
                ++context->data_length;
                if (context->data_length == 64)
                {
                    sha256_transform(context, context->data);
                    context->bit_length += 512;
                    context->data_length = 0;
                }
            }
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 完成 SHA256 填充并输出 32 字节摘要
         * 参数：
         *   context 当前哈希上下文
         *   digest 输出摘要的缓冲区
         * 返回值：
         *   无
         */
        void sha256_final(Sha256Context *context, unsigned char *digest)
        {
            uint64_t bit_length =
                context->bit_length + static_cast<uint64_t>(context->data_length) * 8;
            size_t i;

            context->data[context->data_length] = 0x80;
            ++context->data_length;
            if (context->data_length > 56)
            {
                while (context->data_length < 64)
                {
                    context->data[context->data_length] = 0;
                    ++context->data_length;
                }
                sha256_transform(context, context->data);
                context->data_length = 0;
            }
            while (context->data_length < 56)
            {
                context->data[context->data_length] = 0;
                ++context->data_length;
            }
            for (i = 0; i < 8; ++i)
            {
                context->data[56 + i] =
                    static_cast<unsigned char>((bit_length >> (56 - i * 8)) & 0xFF);
            }
            sha256_transform(context, context->data);
            for (i = 0; i < 8; ++i)
            {
                write_be32(digest + i * 4, context->state[i]);
            }
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 计算 HMAC SHA256 消息认证码
         * 参数：
         *   key 密钥数据
         *   key_length 密钥字节数
         *   message 消息数据
         *   message_length 消息字节数
         *   digest 输出 32 字节摘要的缓冲区
         * 返回值：
         *   无
         */
        void hmac_sha256(const unsigned char *key,
                         size_t key_length,
                         const unsigned char *message,
                         size_t message_length,
                         unsigned char *digest)
        {
            unsigned char key_block[64];
            unsigned char inner_pad[64];
            unsigned char outer_pad[64];
            unsigned char inner_digest[32];
            Sha256Context context;
            size_t i;

            memset(key_block, 0, sizeof(key_block));
            if (key_length > sizeof(key_block))
            {
                sha256_init(&context);
                sha256_update(&context, key, key_length);
                sha256_final(&context, key_block);
            }
            else
            {
                memcpy(key_block, key, key_length);
            }
            for (i = 0; i < sizeof(key_block); ++i)
            {
                inner_pad[i] = static_cast<unsigned char>(key_block[i] ^ 0x36);
                outer_pad[i] = static_cast<unsigned char>(key_block[i] ^ 0x5C);
            }

            sha256_init(&context);
            sha256_update(&context, inner_pad, sizeof(inner_pad));
            sha256_update(&context, message, message_length);
            sha256_final(&context, inner_digest);

            sha256_init(&context);
            sha256_update(&context, outer_pad, sizeof(outer_pad));
            sha256_update(&context, inner_digest, sizeof(inner_digest));
            sha256_final(&context, digest);
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 使用 PBKDF2 HMAC SHA256 派生 32 字节密码摘要
         * 参数：
         *   password 用户密码
         *   salt 随机盐值
         *   salt_length 盐值字节数
         *   iterations 迭代次数
         *   derived 输出摘要的缓冲区
         * 返回值：
         *   无
         */
        void pbkdf2_hmac_sha256(const std::string &password,
                               const unsigned char *salt,
                               size_t salt_length,
                               unsigned long iterations,
                               unsigned char *derived)
        {
            std::vector<unsigned char> salt_block(salt, salt + salt_length);
            unsigned char current[32];
            unsigned char next[32];
            unsigned long iteration;
            size_t i;

            salt_block.push_back(0);
            salt_block.push_back(0);
            salt_block.push_back(0);
            salt_block.push_back(1);
            hmac_sha256(reinterpret_cast<const unsigned char *>(password.data()),
                        password.size(), &salt_block[0], salt_block.size(),
                        current);
            memcpy(derived, current, sizeof(current));
            for (iteration = 1; iteration < iterations; ++iteration)
            {
                hmac_sha256(reinterpret_cast<const unsigned char *>(password.data()),
                            password.size(), current, sizeof(current), next);
                memcpy(current, next, sizeof(current));
                for (i = 0; i < sizeof(current); ++i)
                {
                    derived[i] ^= current[i];
                }
            }
            memset(current, 0, sizeof(current));
            memset(next, 0, sizeof(next));
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 从系统随机源读取指定字节数的随机数据
         * 参数：
         *   buffer 输出随机数据的缓冲区
         *   length 需要读取的字节数
         * 返回值：
         *   成功返回 true，失败返回 false
         */
        bool fill_random(unsigned char *buffer, size_t length)
        {
            int fd = open("/dev/urandom", O_RDONLY);
            size_t offset = 0;
            bool success = true;
            ssize_t count;

            if (fd < 0)
            {
                return false;
            }
            while (offset < length)
            {
                count = read(fd, buffer + offset, length - offset);
                if (count > 0)
                {
                    offset += static_cast<size_t>(count);
                }
                else if (count < 0 && errno == EINTR)
                {
                    continue;
                }
                else
                {
                    success = false;
                    break;
                }
            }
            close(fd);
            return success;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 把字节数组转换为小写十六进制文本
         * 参数：
         *   data 字节数组
         *   length 字节数
         * 返回值：
         *   十六进制文本
         */
        std::string to_hex(const unsigned char *data, size_t length)
        {
            static const char digits[] = "0123456789abcdef";
            std::string text;
            size_t i;

            text.resize(length * 2);
            for (i = 0; i < length; ++i)
            {
                text[i * 2] = digits[(data[i] >> 4) & 0x0F];
                text[i * 2 + 1] = digits[data[i] & 0x0F];
            }
            return text;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 获取单个十六进制字符对应的数值
         * 参数：
         *   character 待转换字符
         * 返回值：
         *   合法时返回 0 到 15，否则返回 -1
         */
        int hex_value(char character)
        {
            if (character >= '0' && character <= '9')
            {
                return character - '0';
            }
            if (character >= 'a' && character <= 'f')
            {
                return character - 'a' + 10;
            }
            if (character >= 'A' && character <= 'F')
            {
                return character - 'A' + 10;
            }
            return -1;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 把十六进制文本解码为字节数组
         * 参数：
         *   text 十六进制文本
         *   bytes 输出字节数组
         * 返回值：
         *   格式合法返回 true，否则返回 false
         */
        bool from_hex(const std::string &text, std::vector<unsigned char> &bytes)
        {
            size_t i;
            int high;
            int low;

            if (text.size() % 2 != 0)
            {
                return false;
            }
            bytes.clear();
            bytes.reserve(text.size() / 2);
            for (i = 0; i < text.size(); i += 2)
            {
                high = hex_value(text[i]);
                low = hex_value(text[i + 1]);
                if (high < 0 || low < 0)
                {
                    return false;
                }
                bytes.push_back(static_cast<unsigned char>((high << 4) | low));
            }
            return true;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 解析严格的无符号十进制整数
         * 参数：
         *   text 十进制文本
         *   value 输出解析结果
         * 返回值：
         *   格式和范围合法返回 true，否则返回 false
         */
        bool parse_ulong(const std::string &text, unsigned long &value)
        {
            unsigned long result = 0;
            size_t i;

            if (text.empty())
            {
                return false;
            }
            for (i = 0; i < text.size(); ++i)
            {
                if (text[i] < '0' || text[i] > '9')
                {
                    return false;
                }
                if (result > (ULONG_MAX - static_cast<unsigned long>(text[i] - '0')) / 10)
                {
                    return false;
                }
                result = result * 10 + static_cast<unsigned long>(text[i] - '0');
            }
            value = result;
            return true;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 以常量时间比较两个等长字节数组
         * 参数：
         *   left 左数组
         *   right 右数组
         *   length 字节数
         * 返回值：
         *   相等返回 true，否则返回 false
         */
        bool constant_time_equal(const unsigned char *left,
                                 const unsigned char *right,
                                 size_t length)
        {
            unsigned char difference = 0;
            size_t i;

            for (i = 0; i < length; ++i)
            {
                difference |= static_cast<unsigned char>(left[i] ^ right[i]);
            }
            return difference == 0;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 生成带算法版本 随机盐 迭代次数和摘要的编码字符串
         * 参数：
         *   password 原始密码
         *   encoded 输出编码后的密码哈希
         * 返回值：
         *   成功返回 true，失败返回 false
         */
        bool hash_password(const std::string &password, std::string &encoded)
        {
            unsigned char salt[KSaltBytes];
            unsigned char derived[KHashBytes];
            char iteration_text[32];
            int written;

            if (!fill_random(salt, sizeof(salt)))
            {
                return false;
            }
            pbkdf2_hmac_sha256(password, salt, sizeof(salt),
                               KPasswordIterations, derived);
            written = sprintf(iteration_text, "%lu", KPasswordIterations);
            if (written <= 0 || static_cast<size_t>(written) >= sizeof(iteration_text))
            {
                memset(derived, 0, sizeof(derived));
                return false;
            }
            encoded = KPasswordHashPrefix;
            encoded += iteration_text;
            encoded += "$";
            encoded += to_hex(salt, sizeof(salt));
            encoded += "$";
            encoded += to_hex(derived, sizeof(derived));
            memset(derived, 0, sizeof(derived));
            return true;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 定义密码校验的三种结果
         * 参数：
         *   无
         * 返回值：
         *   无
         */
        enum PasswordCheckResult
        {
            PASSWORD_MATCH = 0,
            PASSWORD_MISMATCH,
            PASSWORD_INVALID_HASH
        };

        /*
         * 负责人：permanent
         * 功能：
         *   1. 使用存储的算法参数重新派生摘要并校验密码
         * 参数：
         *   password 待校验密码
         *   stored 数据库中保存的编码哈希
         * 返回值：
         *   匹配 不匹配或哈希格式损坏
         */
        PasswordCheckResult verify_password(const std::string &password,
                                            const std::string &stored)
        {
            std::vector<std::string> parts;
            std::vector<unsigned char> salt;
            std::vector<unsigned char> expected;
            unsigned char derived[KHashBytes];
            unsigned long iterations;
            size_t start = 0;
            size_t delimiter;
            PasswordCheckResult result;

            delimiter = stored.find('$', start);
            while (delimiter != std::string::npos)
            {
                parts.push_back(stored.substr(start, delimiter - start));
                start = delimiter + 1;
                delimiter = stored.find('$', start);
            }
            parts.push_back(stored.substr(start));
            if (parts.size() != 4 || parts[0] != "PBKDF2-SHA256")
            {
                return PASSWORD_INVALID_HASH;
            }
            if (!parse_ulong(parts[1], iterations) ||
                iterations < KMinPasswordIterations ||
                iterations > KMaxPasswordIterations)
            {
                return PASSWORD_INVALID_HASH;
            }
            if (!from_hex(parts[2], salt) || salt.size() != KSaltBytes)
            {
                return PASSWORD_INVALID_HASH;
            }
            if (!from_hex(parts[3], expected) || expected.size() != KHashBytes)
            {
                return PASSWORD_INVALID_HASH;
            }
            pbkdf2_hmac_sha256(password, &salt[0], salt.size(), iterations, derived);
            result = constant_time_equal(derived, &expected[0], sizeof(derived))
                         ? PASSWORD_MATCH
                         : PASSWORD_MISMATCH;
            memset(derived, 0, sizeof(derived));
            return result;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 检查绑定文本参数是否超出 SQLite 长度范围
         *   2. 使用显式长度绑定 std::string 并检查返回值
         * 参数：
         *   statement 已准备好的 SQL 语句
         *   index 参数位置
         *   value 待绑定文本
         * 返回值：
         *   绑定成功返回 true，否则返回 false
         */
        bool bind_text(sqlite3_stmt *statement, int index, const std::string &value)
        {
            if (value.size() > static_cast<size_t>(INT_MAX))
            {
                return false;
            }
            return sqlite3_bind_text(statement, index, value.data(),
                                     static_cast<int>(value.size()),
                                     SQLITE_TRANSIENT) == SQLITE_OK;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 判断 SQLite 错误是否确实由用户名主键或唯一约束冲突引起
         * 参数：
         *   primary_result 主错误码
         *   extended_result 扩展错误码
         * 返回值：
         *   是用户名冲突返回 true，否则返回 false
         */
        bool is_username_conflict(int primary_result, int extended_result)
        {
            if ((primary_result & 0xFF) != SQLITE_CONSTRAINT)
            {
                return false;
            }
            return extended_result == SQLITE_CONSTRAINT_PRIMARYKEY ||
                   extended_result == SQLITE_CONSTRAINT_UNIQUE;
        }

        /*
         * 负责人：permanent
         * 功能：
         *   1. 把旧版本写入的明文密码迁移为编码后的密码哈希
         *   2. 在事务中更新全部旧记录，失败时回滚
         * 参数：
         *   db 已打开并完成建表的 SQLite 连接
         * 返回值：
         *   没有旧记录或迁移成功返回 true，失败返回 false
         */
        bool migrate_legacy_passwords(sqlite3 *db)
        {
            sqlite3_stmt *select_stmt = NULL;
            sqlite3_stmt *update_stmt = NULL;
            std::vector<std::pair<std::string, std::string> > legacy;
            std::pair<std::string, std::string> account;
            std::string encoded;
            const unsigned char *text;
            int bytes;
            int rc;
            int finalize_rc;
            size_t i;
            bool success = true;

            rc = sqlite3_prepare_v2(db, "SELECT username, password FROM accounts",
                                    -1, &select_stmt, NULL);
            if (rc != SQLITE_OK)
            {
                return false;
            }
            while ((rc = sqlite3_step(select_stmt)) == SQLITE_ROW)
            {
                text = sqlite3_column_text(select_stmt, 0);
                bytes = sqlite3_column_bytes(select_stmt, 0);
                if (text == NULL || bytes < 0)
                {
                    success = false;
                    break;
                }
                account.first.assign(reinterpret_cast<const char *>(text),
                                     static_cast<size_t>(bytes));
                text = sqlite3_column_text(select_stmt, 1);
                bytes = sqlite3_column_bytes(select_stmt, 1);
                if (text == NULL || bytes < 0)
                {
                    success = false;
                    break;
                }
                account.second.assign(reinterpret_cast<const char *>(text),
                                      static_cast<size_t>(bytes));
                if (account.second.compare(0, strlen(KPasswordHashPrefix),
                                           KPasswordHashPrefix) != 0)
                {
                    legacy.push_back(account);
                }
            }
            if (rc != SQLITE_DONE)
            {
                success = false;
            }
            finalize_rc = sqlite3_finalize(select_stmt);
            if (finalize_rc != SQLITE_OK)
            {
                success = false;
            }
            if (!success || legacy.empty())
            {
                return success;
            }

            if (sqlite3_exec(db, "BEGIN IMMEDIATE", NULL, NULL, NULL) != SQLITE_OK)
            {
                return false;
            }
            rc = sqlite3_prepare_v2(db, "UPDATE accounts SET password=? WHERE username=?",
                                    -1, &update_stmt, NULL);
            if (rc != SQLITE_OK)
            {
                success = false;
            }
            for (i = 0; success && i < legacy.size(); ++i)
            {
                if (!hash_password(legacy[i].second, encoded))
                {
                    success = false;
                    break;
                }
                if (!bind_text(update_stmt, 1, encoded) ||
                    !bind_text(update_stmt, 2, legacy[i].first) ||
                    sqlite3_step(update_stmt) != SQLITE_DONE)
                {
                    success = false;
                    break;
                }
                sqlite3_reset(update_stmt);
                sqlite3_clear_bindings(update_stmt);
            }
            if (update_stmt != NULL)
            {
                finalize_rc = sqlite3_finalize(update_stmt);
                if (finalize_rc != SQLITE_OK)
                {
                    success = false;
                }
            }
            if (success)
            {
                success = sqlite3_exec(db, "COMMIT", NULL, NULL, NULL) == SQLITE_OK;
            }
            if (!success)
            {
                sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            }
            return success;
        }
    }

    const char *const KCreateTableSql = {
        "CREATE TABLE IF NOT EXISTS accounts ("
        "username TEXT PRIMARY KEY,"
        "password TEXT NOT NULL"
        ");"};
    /*
     * 负责人：permanent
     * 功能：
     *   1. 保存 SQLite 数据库路径
     *   2. 打开数据库并建立账号表
     *   3. 把旧版本明文密码迁移为哈希并保证 password 列只保存编码后的密码哈希
     * 参数：
     *   db_path SQLite 数据库文件路径
     * 返回值：
     *   无
     */
    SqliteAccountService::SqliteAccountService(const std::string &db_path)
        : db_path_(db_path),
                      db_(NULL)
    {
        sqlite3 *raw = NULL;
        if (sqlite3_open(db_path.c_str(), &raw) != SQLITE_OK)
        {
            if (raw != NULL)
                sqlite3_close(raw);
            return;
        }
        db_ = raw;
        if (sqlite3_exec(db_, KCreateTableSql, NULL, NULL, NULL) != SQLITE_OK)
        {
            sqlite3_close(db_);
            db_ = NULL;
        }
        else if (!migrate_legacy_passwords(db_))
        {
            sqlite3_close(db_);
            db_ = NULL;
        }
    }

    /*
     * 负责人：permanent
     * 功能：
     *   1. 关闭 SQLite 数据库连接
     * 参数：
     *   无
     * 返回值：
     *   无
     */
    SqliteAccountService::~SqliteAccountService()
    {
        if (db_ != NULL)
        {
            sqlite3_close(db_);
            db_ = NULL;
        }
    }

    /*
     * 负责人：permanent
     * 功能：
     *   1. 为密码生成随机盐和慢哈希
     *   2. 向 SQLite 账号表写入用户名和密码哈希
     * 参数：
     *   username 待注册用户名
     *   password 待注册密码
     * 返回值：
     *   ACCOUNT_OK 表示成功；ACCOUNT_USERNAME_TAKEN 表示用户名已存在；
     *   ACCOUNT_INVALID_INPUT 表示输入不合法；
     *   ACCOUNT_STORAGE_ERROR 表示 SQLite 操作失败或随机源不可用
     */
    AccountResult SqliteAccountService::register_account(const std::string &username,
                                                         const std::string &password)
    {
        std::string encoded;
        sqlite3_stmt *stmt = NULL;
        int rc;
        int extended_rc;
        int finalize_rc;

        if (username.empty() || password.empty())
        {
            return ACCOUNT_INVALID_INPUT;
        }
        if (db_ == NULL)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        if (!hash_password(password, encoded))
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        const char *sql = "INSERT INTO accounts(username, password) VALUES(?, ?)";
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        if (!bind_text(stmt, 1, username) || !bind_text(stmt, 2, encoded))
        {
            sqlite3_finalize(stmt);
            return ACCOUNT_STORAGE_ERROR;
        }
        rc = sqlite3_step(stmt);
        extended_rc = sqlite3_extended_errcode(db_);
        finalize_rc = sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE)
        {
            return finalize_rc == SQLITE_OK ? ACCOUNT_OK : ACCOUNT_STORAGE_ERROR;
        }
        if (is_username_conflict(rc, extended_rc))
        {
            return ACCOUNT_USERNAME_TAKEN;
        }
        return ACCOUNT_STORAGE_ERROR;
    }

    /*
     * 负责人：permanent
     * 功能：
     *   1. 查询用户名对应的密码哈希
     *   2. 使用 PBKDF2 HMAC SHA256 验证密码
     * 参数：
     *   username 用户名
     *   password 密码
     * 返回值：
     *   ACCOUNT_OK 表示认证成功；
     *   ACCOUNT_INVALID_CREDENTIALS 表示账号或密码错误；
     *   ACCOUNT_STORAGE_ERROR 表示 SQLite 操作失败或数据库哈希损坏
     */
    AccountResult SqliteAccountService::authenticate(const std::string &username,
                                                     const std::string &password)
    {
        sqlite3_stmt *stmt = NULL;
        const unsigned char *stored_text;
        int stored_bytes;
        int rc;
        int finalize_rc;
        AccountResult result;
        PasswordCheckResult check_result;

        if (db_ == NULL)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        if (username.empty() || password.empty())
        {
            return ACCOUNT_INVALID_CREDENTIALS;
        }
        const char *const sql = "SELECT password FROM accounts WHERE username=?";
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        if (!bind_text(stmt, 1, username))
        {
            sqlite3_finalize(stmt);
            return ACCOUNT_STORAGE_ERROR;
        }
        rc = sqlite3_step(stmt);
        result = ACCOUNT_INVALID_CREDENTIALS;
        if (rc == SQLITE_ROW)
        {
            stored_text = sqlite3_column_text(stmt, 0);
            stored_bytes = sqlite3_column_bytes(stmt, 0);
            if (stored_text == NULL || stored_bytes <= 0)
            {
                result = ACCOUNT_STORAGE_ERROR;
            }
            else
            {
                std::string stored(reinterpret_cast<const char *>(stored_text),
                                   static_cast<size_t>(stored_bytes));
                finalize_rc = sqlite3_finalize(stmt);
                stmt = NULL;
                if (finalize_rc != SQLITE_OK)
                {
                    return ACCOUNT_STORAGE_ERROR;
                }
                check_result = verify_password(password, stored);
                if (check_result == PASSWORD_MATCH)
                {
                    result = ACCOUNT_OK;
                }
                else if (check_result == PASSWORD_INVALID_HASH)
                {
                    result = ACCOUNT_STORAGE_ERROR;
                }
            }
        }
        else if (rc != SQLITE_DONE)
        {
            result = ACCOUNT_STORAGE_ERROR;
        }
        if (stmt != NULL)
        {
            finalize_rc = sqlite3_finalize(stmt);
            if (finalize_rc != SQLITE_OK)
            {
                result = ACCOUNT_STORAGE_ERROR;
            }
        }
        return result;
    }

    /*
     * 负责人：permanent
     * 功能：
     *   1. 查询 SQLite 账号表中是否存在该用户名
     * 参数：
     *   username 待查询用户名
     * 返回值：
     *   存在返回 true，不存在或查询失败返回 false
     */
    bool SqliteAccountService::username_exists(const std::string &username) const
    {
        sqlite3_stmt *stmt = NULL;
        int rc;
        int finalize_rc;
        bool exists;

        if (db_ == NULL)
        {
            return false;
        }
        const char *const sql = "SELECT 1 FROM accounts WHERE username=? LIMIT 1";
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK)
        {
            return false;
        }
        if (!bind_text(stmt, 1, username))
        {
            sqlite3_finalize(stmt);
            return false;
        }
        rc = sqlite3_step(stmt);
        exists = (rc == SQLITE_ROW);
        finalize_rc = sqlite3_finalize(stmt);
        if (finalize_rc != SQLITE_OK)
        {
            return false;
        }
        return exists;
    }

} // namespace chatroom
