#include "server/server.hpp"

namespace chatroom {

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 保存监听端口和线程池工作线程数量，初始化共享状态字段
 * 参数：
 *   port 监听端口，默认 8888
 *   worker_count 工作线程数量，默认 8
 * 返回值：
 *   无
 */
Server::Server(int port, size_t worker_count)
    : port_(port),
      listen_fd_(-1),
      next_message_id_(1),
      running_(false),
      thread_pool_(static_cast<int>(worker_count)),
      next_id_(1),
      account_service_(NULL)
      //初始化列表
{
    // TODO: 初始化 pthread_mutex_t state_mutex_
	pthread_mutex_init(&state_mutex_, NULL);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 释放服务端占用的资源
 * 参数：
 *   无
 * 返回值：
 *   无
 */
Server::~Server()
{
    stop();
    //线程池关闭工作线程
    thread_pool_.shutdown();
    //销毁锁
    pthread_mutex_destroy(&state_mutex_);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 辅助函数，将fd设置成非阻塞
 * 参数：
 *   fd
 * 返回值：
 *   是否成功
 */
static bool set_nonblock(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 启动监听和线程池，进入 accept 循环
 * 参数：
 *   无
 * 返回值：
 *   0 表示正常停止；非 0 表示启动失败
 */
int Server::run()
{
    std::string error;

    //创建监听套接字
    if (!start_listening(error)) {
        view_.show_error(error);
        return 1;
    }

    //设置监听套接字为非阻塞
    if (!set_nonblock(listen_fd_)) {
        view_.show_error("监听 socket 非阻塞设置失败");
        close(listen_fd_);
        listen_fd_ = -1;
        return 1;
    }

    //创建epoll对象内fd
    if (!epoll_.create()) {
        view_.show_error("epoll 创建失败");
        close(listen_fd_);
        listen_fd_ = -1;
        return 1;
    }

    //注册监听套接字
    //data传NULL，表示监听套接字
    if (!epoll_.add(listen_fd_, EPOLLIN, NULL)) {
        view_.show_error("监听 socket 注册 epoll 失败");
        epoll_.close();
        close(listen_fd_);
        listen_fd_ = -1;
        return 1;
    }

    pthread_mutex_lock(&state_mutex_);
    running_ = true;
    pthread_mutex_unlock(&state_mutex_);

    view_.show_startup(port_);

    while (true) {
        bool is_running;

        //设置运行状态
        pthread_mutex_lock(&state_mutex_);
        is_running = running_;
        pthread_mutex_unlock(&state_mutex_);

        if (!is_running) {
            break;
        }

        EpollEvent events[64];
        //等待事件，最多等1s
        int n = epoll_.wait(events, 64, 1000);

        //错误
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        //逐个处理已经发生的事件
        for (int i = 0; i < n; ++i) {
            if (events[i].data == NULL) {
                //监听并连接
                accept_clients();
            }
            else {
                //客户端事件
                Session* session = static_cast<Session*>(events[i].data);
                handle_io(session, events[i].events);
            }
        }
    }

    //退出清理
    close(listen_fd_);
    listen_fd_ = -1;

    thread_pool_.shutdown();
    cleanup_sessions();

    epoll_.close();

    view_.show_shutdown();
    return 0;
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 请求服务端停止运行
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Server::stop()
{
    pthread_mutex_lock(&state_mutex_);
    running_ = false;
    pthread_mutex_unlock(&state_mutex_);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 设置 V1.0 的账号服务指针
 * 参数：
 *   account_service SQLite 账号服务或其他账号服务实现
 * 返回值：
 *   无
 */
void Server::set_account_service(AccountService* account_service)
{
    account_service_ = account_service;
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 创建监听 socket
 * 参数：
 *   error 失败时写入错误原因
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Server::start_listening(std::string& error)
{
    // TODO: 创建监听 socket
    //检查端口范围
    error.clear();
    if(port_<=0||port_>65535){
        error="端口范围不合法";
        return false;
    }

    //创建监听套接字
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0){
        error=std::string("socket失败:")+strerror(errno);
        return false;
    }

    //设置套接字属性为端口快速复用
    int reuse=1;
    if(setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse))<0){
        error=std::string("setsocket失败:")+strerror(errno);
        close(fd);
        return false;
    }

    //用于接收客户端地址信息结构体
    struct sockaddr_in address;

    //填充地址信息结构体
    address.sin_family=AF_INET;
    //监听本机所有网卡地址
    address.sin_addr.s_addr=htonl(INADDR_ANY);
    address.sin_port=htons((unsigned short)port_);

    //绑定端口
    if(bind(fd,(struct sockaddr*)&address,sizeof(address))<0){
        error=std::string("bind失败")+strerror(errno);
        close(fd);
        return false;
    }

    //启动监听
    if(listen(fd,66)<0){
        error=std::string("listen失败:")+strerror(errno);
        close(fd);
        return false;
    }

    //将局部变量赋值给成员变量，监听套接字启动成功
    listen_fd_=fd;
    return true;
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 运行主线程 accept 循环
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Server::accept_clients(){
    //非阻塞监听
    while(true){
        int fd=accept(listen_fd_,NULL,NULL);

        if(fd<0){
            //被信号打断重试
            if (errno==EINTR)continue;
            //没有更多连接
            if (errno==EAGAIN||errno==EWOULDBLOCK)break;
            break;
        }

        //将新客户端socket设置为非阻塞
        if (!set_nonblock(fd)) {
            close(fd);
            continue;
        }

        Session* session=new Session(fd);
        session->id_=next_id_++;            //分配唯一连接编号

        // 只有主线程处理 epoll 事件，注册成功后再把会话交给工作线程。
        if (!epoll_.add(fd, EPOLLIN, session)) {
            close(fd);
            delete session;
            continue;
        }

        //放入map以供线程池查找
        pthread_mutex_lock(&state_mutex_);
        sessions_[session->id_]=session;
        pthread_mutex_unlock(&state_mutex_);
    }
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 读取客户端请求
 * 参数：
 *   Session指针
 * 返回值：
 *   是否成功
 */
bool Server::read_client(Session* session)
{
    char buf[4096];

    //循环recv直到缓存区空
    while (true) {
        ssize_t n=recv(session->fd(),buf,sizeof(buf),0);

        if (n > 0) {
            std::string& line = session->inbuf_;
            for (ssize_t i = 0; i < n; ++i) {
                if (buf[i] == '\n') {
                    // 和 read_line 一样接受 LF 与 CRLF，包括分次收到的 CR 和 LF。
                    if (!line.empty() && line[line.size() - 1] == '\r') {
                        line.erase(line.size() - 1);
                    }
                    enqueue_request(session, line);
                    line.clear();
                } else if (line.size() < kMaxLineBytes + 2) {
                    // 多留两字节，超长行即使去掉末尾 CR 仍会由解析器按序报错。
                    // 丢弃其余字节直到 LF，下一行可继续使用同一连接。
                    line.push_back(buf[i]);
                }
            }
            continue;
        }
        if (n==0)return false;                          //客户端关闭连接
        if (errno==EINTR) continue;
        if (errno==EAGAIN||errno==EWOULDBLOCK)break;    //读完了,等待下一次epoll通知
        return false;                                   //读取错误
    }

    return true;
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理事件种类
 * 参数：
 *   Session指针 事件
 * 返回值：
 *   无
 */
void Server::handle_io(Session* session, uint32_t events)
{
    //可读事件,读取并拆行
    if(events&EPOLLIN){
        if(!read_client(session)){
            close_session(session);
            return;
        }
    }

    // 错误或挂断事件
    if(events&(EPOLLERR|EPOLLHUP))close_session(session);
}
/*
 * 负责人：青麈舰
 * 功能：
 *   1. 将客户端请求交给线程池
 * 参数：
 *   Session指针 请求
 * 返回值：
 *   是否成功
 */
void Server::enqueue_request(Session* session,
                             const std::string& line)
{
    bool start_task=false;
    uint64_t session_id = 0;

    pthread_mutex_lock(&state_mutex_);
    session->reqs_.push(line);
    session_id=session->id_;

    if(!session->busy_){
        session->busy_=true;
        start_task=true;
    }
    pthread_mutex_unlock(&state_mutex_);

    if(start_task){
        SessionTask* task=new SessionTask;
        task->server=this;
        task->id=session_id;
        thread_pool_.addTask(Server::session_task, task);
    }
}
/*
 * 负责人：青麈舰
 * 功能：
 *   1. 桥接函数，用于将任务打包给线程池
 * 参数：
 *   任务
 * 返回值：
 *   无
 */
void Server::session_task(void* argument)
{
    SessionTask* task=static_cast<SessionTask*>(argument);
    //处理请求
    task->server->process_session(task->id);

    delete task;
}
/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理请求
 * 参数：
 *   会话id
 * 返回值：
 *   无
 */
void Server::process_session(uint64_t id)
{
    while(true){
        Session* session;
        std::string line;

        pthread_mutex_lock(&state_mutex_);

        std::map<uint64_t,Session*>::iterator it=sessions_.find(id);

        if (it==sessions_.end()) {
            pthread_mutex_unlock(&state_mutex_);
            return;
        }

        session=it->second;

        if (session->reqs_.empty()) {
            session->busy_=false;
            pthread_mutex_unlock(&state_mutex_);
            return;
        }

        line=session->reqs_.front();
        session->reqs_.pop();

        Request request;
        std::string error;

        if(!parse_client_request(line, request, error)){
            send_error_locked(session,error.empty()? error_code::kBadParams:error,"请求格式错误");
        }
        else handle_request_locked(session, request);

        pthread_mutex_unlock(&state_mutex_);
    }
}

// /*
//  * 负责人：青麈舰
//  * 功能：
//  *   1. 运行主线程 accept 循环
//  * 参数：
//  *   无
//  * 返回值：
//  *   无
//  */
// void Server::accept_loop()
// {
//     // TODO: 接受连接并提交会话任务
//     while(true){
//         bool is_running=false;
//         int listen_fd=-1;

//         //检测服务端是否在运行
//         pthread_mutex_lock(&state_mutex_);
//         is_running=running_;
//         listen_fd=listen_fd_;
//         pthread_mutex_unlock(&state_mutex_);

//         if(!is_running||listen_fd<0){
//             break;
//         }

//         //客户端地址信息
//         struct sockaddr_in client_address;
//         socklen_t client_address_length=sizeof(client_address);

//         //阻塞连接，创建客户端套接字描述符
//         int client_fd=accept(listen_fd,
//                             (struct sockaddr*)&client_address,
//                             &client_address_length);

//         //当accept失败
//         if(client_fd<0){
//             //因为对服务端的操作而终端accept
//             if(errno==EINTR){
//                 continue;
//             }
//             //其他错误
//             break;
//         }

//         //成功接收客户端套接字，创建会话
//         Session* session=new Session(client_fd);

//         //将所有已连接客户端加入活跃用户表，以在关闭服务端时切断连接
//         pthread_mutex_lock(&state_mutex_);
//         active_sessions_[client_fd]=session;
//         pthread_mutex_unlock(&state_mutex_);

//         //打包任务信息
//         ClientTask*task=new ClientTask;
//         task->server=this;
//         task->session=session;

//         //将任务放进线程池任务队列
//         thread_pool_.addTask(Server::serve_client_task,task);
//     }
// }
// /*
//  * 负责人：青麈舰
//  * 功能：
//  *   1. 桥接函数，用于调用server_cilent成员函数
//  * 参数：
//  *   任务指针
//  * 返回值：
//  *   无
//  */
// void Server::serve_client_task(void* argument){
//     //创建对象指针并将参数转化为对象类型的指针赋值给局部变量
//     ClientTask* task=static_cast<ClientTask*>(argument);
//     task->server->serve_client(task->session);

//     //分别释放task申请的内存
//     delete task->session;
//     delete task;
// }

// /*
//  * 负责人：青麈舰
//  * 功能：
//  *   1. 在 pthread 工作线程中读取并处理一个连接
//  * 参数：
//  *   session 需要处理的连接会话
//  * 返回值：
//  *   无
//  */
// void Server::serve_client(Session* session)
// {
//     // TODO: 读取请求并处理
//     while (true){
//         std::string line;

//         //阻塞读取信息
//         LineReadResult result=read_line(session->fd(),line);

//         //处理读取结果
//         if(result==LINE_TOO_LONG){
//             //加锁来发送错误信息
//             pthread_mutex_lock(&state_mutex_);
//             send_error_locked(session,error_code::kLineTooLong,"消息过长");
//             pthread_mutex_unlock(&state_mutex_);
//             continue;
//         }

//         //LINE_CLOSED||LINE_ERROR
//         if(result!=LINE_OK)break;

//         //解析客户端请求
//         Request request;
//         std::string parse_error;
//         if(!parse_client_request(line,request,parse_error)){
//             //先设置成默认值请求参数错误
//             std::string code=error_code::kBadParams;
//             //若有具体错误信息，赋值给code
//             if(!parse_error.empty())code=parse_error;
//             //发送错误信息
//             pthread_mutex_lock(&state_mutex_);
//             send_error_locked(session,code,"请求格式错误");
//             pthread_mutex_unlock(&state_mutex_);
//             continue;
//         }

//         //请求没有错误，正常处理客户端请求
//         pthread_mutex_lock(&state_mutex_);
//         handle_request_locked(session, request);
//         pthread_mutex_unlock(&state_mutex_);

//     }

//     //先处理客户端下线，借fd将用户移除活跃用户表
//     pthread_mutex_lock(&state_mutex_);
//     handle_disconnect_locked(session);
//     active_sessions_.erase(session->fd());
//     pthread_mutex_unlock(&state_mutex_);

//     //后关闭客户端套接字
//     if(session->fd()>=0)close(session->fd());

// }

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 根据请求类型分发到对应处理器
 * 参数：
 *   session 发起请求的会话
 *   request 已解析的客户端请求
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_request_locked(Session* session, const Request& request)
{
    // TODO: 分发请求
    switch (request.type)
    {
    //游客登录
    case REQUEST_LOGIN:
        handle_login_locked(session, request);
        break;

    //注册
    case REQUEST_REGISTER:
        handle_register_locked(session, request);
        break;

    //账户登录
    case REQUEST_ACCOUNT_LOGIN:
        handle_account_login_locked(session, request);
        break;

    case REQUEST_PUBLIC_CHAT:
    //公共聊天
    case REQUEST_SAY:
        handle_public_chat_locked(session, request.text);
        break;
    
    //私聊
    case REQUEST_MSG:
        handle_private_chat_locked(session,request.target,request.text);
        break;

    //查看在线用户表
    case REQUEST_USERS:
        handle_users_locked(session);
        break;

    //未知请求
    case REQUEST_INVALID:
    default:
        send_error_locked(session,error_code::kUnknownCommand, "未知命令");
        break;
    }
}


/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理游客昵称登录请求
 * 参数：
 *   session 发起登录的会话
 *   request 登录请求，使用其中的 nickname 字段
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_login_locked(Session* session, const Request& request)
{
    // TODO: 处理游客昵称登录
    //检查是否已经登录
    if(session->is_logged_in()){
        send_error_locked(session,error_code::kAlreadyLoggedIn,"已经登录");
        return;
    }

    //检查昵称格式
    if(!is_valid_nickname(request.nickname)){
        send_error_locked(session,error_code::kNicknameInvalid,"昵称不合法");
        return;
    }

    //检查昵称是否被占用
    if(online_.contains(request.nickname)){
        send_error_locked(session,error_code::kNicknameTaken,"昵称已被占用");
        return;
    }

    //添加用户到在线用户表
    if(!online_.add(request.nickname,session)){
        send_error_locked(session,error_code::kInternal,"在线用户添加失败");
        return;
    }

    //设置session登录状态
    session->set_logged_in(request.nickname);

    //创建LOGIN_OK事件
    Event login_ok;
    login_ok.type=EVENT_LOGIN_OK;
    login_ok.id=0;
    login_ok.timestamp=current_time_hhmmss();
    login_ok.nickname=request.nickname;
    //发送事件到请求用户
    send_event_locked(session,login_ok);
    //通知其他用户
    notify_join_locked(session);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理账号注册请求
 * 参数：
 *   session 发起注册的会话
 *   request 注册请求，使用 username 和 password 字段
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_register_locked(Session* session, const Request& request)
{
    // TODO: 调用 account_service_ 注册账号
    //检查注册功能是否开启
    if (account_service_ == NULL){
        send_error_locked(session,error_code::kAccountUnavailable,"账号服务不可用");
        return;
    }

    //或许注册结果
    AccountResult result=account_service_->register_account(request.username,request.password);
    //注册成功
    if (result == ACCOUNT_OK){
        Event event;
        event.type = EVENT_REGISTER_OK;

        send_event_locked(session, event);
        return;
    }

    //注册失败
    //重名
    if (result == ACCOUNT_USERNAME_TAKEN){
        send_error_locked(session,error_code::kAccountUsernameTaken,"用户名已存在");
    }
    //信息不合法
    else if (result == ACCOUNT_INVALID_INPUT){
        send_error_locked(session,error_code::kAccountInvalidInput,"用户名或密码不合法");
    }
    //存储失败
    else if (result == ACCOUNT_STORAGE_ERROR){
        send_error_locked(session,error_code::kAccountStorageError,"账号存储失败");
    }
    else{
        send_error_locked(session,error_code::kInternal,"账号注册失败");
    }
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理账号登录请求
 * 参数：
 *   session 发起账号登录的会话
 *   request 账号登录请求，使用 username 和 password 字段
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_account_login_locked(Session* session, const Request& request)
{
    // TODO: 调用 account_service_ 校验账号
    //是否已经登录
    if (session->is_logged_in()){
        send_error_locked(session,error_code::kAlreadyLoggedIn,"已经登录");
        return;
    }

    //检查账号登录服务功能是否开启
    if (account_service_ == NULL){
        send_error_locked(session,
                          error_code::kAccountUnavailable,
                          "账号服务不可用");
        return;
    }

    //获取登录结果
    AccountResult result =account_service_->authenticate(request.username,request.password);

    //注册失败
    if (result != ACCOUNT_OK){
        if (result == ACCOUNT_INVALID_CREDENTIALS){
            send_error_locked(session,error_code::kAccountLoginFailed,"用户名或密码错误");
        }
        else if (result == ACCOUNT_INVALID_INPUT){
            send_error_locked(session,error_code::kAccountInvalidInput, "用户名或密码不合法");
        }
        else if (result == ACCOUNT_STORAGE_ERROR){
            send_error_locked(session,error_code::kAccountStorageError,"账号存储失败");
        }
        else
        {
            send_error_locked(session,
                              error_code::kInternal,
                              "账号登录失败");
        }
        return;
    }

    //将登录用户添加至在线用户表
    //已经在线
    if (online_.contains(request.username)){
        send_error_locked(session, error_code::kNicknameTaken,"用户名已经在线");
        return;
    }
    //添加失败
    if (!online_.add(request.username, session)){
        send_error_locked(session,error_code::kInternal,"在线用户添加失败");
        return;
    }
    //修改session登陆状态
    session->set_logged_in(request.username);

    Event login_ok;
    login_ok.type = EVENT_LOGIN_OK;
    login_ok.timestamp = current_time_hhmmss();
    login_ok.nickname = request.username;

    //发送登录成功消息
    send_event_locked(session, login_ok);
    //广播登录消息
    notify_join_locked(session);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理公共聊天请求
 * 参数：
 *   session 发送消息的会话
 *   text 聊天正文
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_public_chat_locked(Session* session, const std::string& text)
{
    // TODO: 广播公共聊天
    //检查是否登录
    if(!session->is_logged_in()){
        send_error_locked(session,error_code::kNotLoggedIn,"请先登录");
        return;
    }

    //检查消息是否为空
    if(text.empty()){
        send_error_locked(session,error_code::kMessageEmpty,"消息不能为空");
        return;
    }

    //检查消息长度
    if (text.size()>kMaxMessageBytes){
        send_error_locked(session, error_code::kMessageTooLong,"消息过长");
        return;
    }

    //检查格式是否正确(即utf-8)
    if (!is_valid_utf8(text)){
        send_error_locked(session,error_code::kInvalidUtf8,"消息不是合法 UTF8");
        return;
    }

    //检查消息内容是否合法
    if (!is_valid_message(text)){
        send_error_locked(session, error_code::kMessageEmpty,"消息内容不合法");
        return;
    }

    //创建消息事件
    Event event;
    event.type=EVENT_CHAT;
    event.id=next_message_id_;
    ++next_message_id_;
    event.timestamp = current_time_hhmmss();
    event.from = session->nickname();
    event.text = text;
    //广播给所有其他用户
    broadcast_event_locked(event, NULL);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理私聊请求
 * 参数：
 *   session 发送私聊的会话
 *   target 目标昵称
 *   text 私聊正文
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_private_chat_locked(Session* session,
                                        const std::string& target,
                                        const std::string& text)
{
    // TODO: 向目标发送私聊
    //检查用户是否登录
    if (!session->is_logged_in()){
        send_error_locked(session,error_code::kNotLoggedIn,"请先登录");
        return;
    }

    //检查目标昵称是否合法
    if (target.empty() || !is_valid_nickname(target)){
        send_error_locked(session,error_code::kNicknameInvalid,"目标昵称不合法");
        return;
    }

    //目标昵称不能为自己
    if (target==session->nickname()){
        send_error_locked(session,error_code::kTargetSelf,"不能给自己发私聊");
        return;
    }

    //查找在线用户列表中目标用户是否在线
    Session* target_session=online_.find(target);
    //不在线
    if (target_session == NULL||!target_session->is_logged_in()){
        send_error_locked(session,error_code::kTargetOffline,"目标用户不在线");
        return;
    }
    
    //检查消息内容
    //消为空
    if (text.empty()){
        send_error_locked(session,error_code::kMessageEmpty,"消息不能为空");
        return;
    }
    //过长
    if (text.size() > kMaxMessageBytes){
        send_error_locked(session,error_code::kMessageTooLong,"消息过长");
        return;
    }
    //格式错误
    if (!is_valid_utf8(text)){
        send_error_locked(session,error_code::kInvalidUtf8,"消息不是合法 UTF8");
        return;
    }
    //内容不合法
    if (!is_valid_message(text)){
        send_error_locked(session,error_code::kMessageEmpty,"消息内容不合法");
        return;
    }

    Event event;
    event.type = EVENT_PRIVATE;
    event.id = next_message_id_;
    ++next_message_id_;
    event.timestamp = current_time_hhmmss();
    event.from = session->nickname();
    event.to = target;
    event.text = text;

    //发给私聊双方
    send_event_locked(target_session, event);
    send_event_locked(session, event);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理在线用户列表请求
 * 参数：
 *   session 发起请求的会话
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_users_locked(Session* session)
{
    // TODO: 返回在线用户列表
    //请求用户未登录
    if(!session->is_logged_in()){
        send_error_locked(session,error_code::kNotLoggedIn,"请先登录");
        return;
    }

    //USERLIST事件
    Event event;
    event.type = EVENT_USER_LIST;
    event.users = online_nicknames_locked();

    //发送给请求者
    send_event_locked(session, event);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 处理会话断开，移除在线状态并广播离开通知
 * 参数：
 *   session 已经断开的会话
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::handle_disconnect_locked(Session* session)
{
    // TODO: 清理会话并广播离开通知
    //用户未登录
    if (!session->is_logged_in()) return;

    std::string nickname=session->nickname();
    bool removed = online_.remove(nickname);
    session->clear_login();

    ///广播下线消息
    if (removed) notify_leave_locked(session, nickname);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 向单个会话发送一个服务端事件
 * 参数：
 *   session 目标会话
 *   event 要发送的事件
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::send_event_locked(Session* session, const Event& event)
{
    // TODO: 发送事件
    //将事件转成协议文本
    std::string line=encode_event(event);
    line.push_back('\n');
    //将文本写入会话套接字
    //非阻塞
    size_t sent=0;
    while(sent<line.size()){
        ssize_t n=send(session->fd(),line.data()+sent,line.size()-sent,MSG_NOSIGNAL | MSG_DONTWAIT);

        if (n>0){
            sent+=static_cast<size_t>(n);
            continue;
        }

        if (n < 0 && errno == EINTR)continue;

        shutdown(session->fd(),SHUT_RDWR);
        return;
    }
}
/*
 * 负责人：青麈舰
 * 功能：
 *   1. 关闭连接，清理session
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Server::close_session(Session* session)
{
    int fd = session->fd();
    uint64_t session_id=session->id_;

    pthread_mutex_lock(&state_mutex_);

    //如果用户已登录,从在线表移除并通知其他人
    handle_disconnect_locked(session);

    //工作线程按id查找时就找不到了
    sessions_.erase(session_id);

    pthread_mutex_unlock(&state_mutex_);

    //从epoll移除,再关闭fd
    epoll_.remove(fd);
    close(fd);

    delete session;
}
/*
 * 负责人：青麈舰
 * 功能：
 *   1. 关闭所有连接，清理所有session
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Server::cleanup_sessions()
{
    std::map<uint64_t, Session*>::iterator it;

    for (it = sessions_.begin(); it != sessions_.end(); ++it) {
        int fd = it->second->fd();

        epoll_.remove(fd);
        close(fd);
        delete it->second;
    }

    sessions_.clear();
}
/*
 * 负责人：青麈舰
 * 功能：
 *   1. 向单个会话发送错误事件
 * 参数：
 *   session 目标会话
 *   code 错误码
 *   text 错误说明
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::send_error_locked(Session* session,
                               const std::string& code,
                               const std::string& text)
{
    // TODO: 发送错误事件
    Event event;
    event.type = EVENT_ERROR;
    event.code = code;
    event.text = text;

    send_event_locked(session, event);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 向所有在线用户广播事件
 * 参数：
 *   event 要广播的事件
 *   exclude 不接收该事件的会话，可为 NULL
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::broadcast_event_locked(const Event& event, Session* exclude)
{
    // TODO: 广播事件
    //获取在线用户表
    std::vector<std::string>nicknames=online_.nicknames();
    for(size_t i=0;i<nicknames.size();++i){
        //使用size_t(无符号整数)以计数
        //根据昵称查找session
        Session* target=online_.find(nicknames[i]);
        //不存在或为被排除用户
        if (target==NULL||target==exclude)continue;

        send_event_locked(target, event);
    }
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 向其他在线用户广播新用户加入通知
 * 参数：
 *   joined 新登录的会话
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::notify_join_locked(Session* joined)
{
    // TODO: 广播加入通知
    std::string text = joined->nickname() + " 加入了聊天室";
    //生成系统事件
    Event event = make_system_event_locked(text);
    broadcast_event_locked(event, joined);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 向剩余在线用户广播离开通知
 * 参数：
 *   left 已经离开的会话
 *   nickname 离开用户的昵称
 * 返回值：
 *   无
 * 调用条件：调用者必须已经持有 state_mutex_
 */
void Server::notify_leave_locked(Session* left, const std::string& nickname)
{
    // TODO: 广播离开通知
    std::string text = nickname + " 离开了聊天室";
    //生成系统事件
    Event event = make_system_event_locked(text);
    broadcast_event_locked(event, left);
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 获取当前在线昵称列表
 * 参数：
 *   无
 * 返回值：
 *   按昵称排序的在线昵称列表
 * 调用条件：调用者必须已经持有 state_mutex_
 */
std::vector<std::string> Server::online_nicknames_locked() const
{
    // TODO: 获取在线昵称
    return online_.nicknames();
}

/*
 * 负责人：青麈舰
 * 功能：
 *   1. 生成带服务端时间的系统通知事件
 * 参数：
 *   text 系统通知正文
 * 返回值：
 *   系统通知 Event 对象
 * 调用条件：调用者必须已经持有 state_mutex_
 */
Event Server::make_system_event_locked(const std::string& text) const
{
    // TODO: 生成系统事件
    Event event;
    event.type = EVENT_SYSTEM;
    event.timestamp = current_time_hhmmss();
    event.text = text;

    return event;
}

}  // namespace chatroom
