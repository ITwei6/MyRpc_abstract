#pragma once
#include <string>
#include "fields.hpp"
#include <memory>
#include <functional>
namespace tewrpc
{
    /*对消息的抽象，包含基本的信息(消息类型，消息id)与通用的功能接口，具体的功能由派生类来实现*/
    class BaseMessage
    {
    public:
        using ptr = std::shared_ptr<BaseMessage>;
        // 设置消息的类型
        virtual void SetType(const MTYPE &mtype)
        {
            _mtype = mtype;
        }
        // 获取消息的类型
        virtual MTYPE Mtype()
        {
            return _mtype;
        }
        // 设置消息的id
        virtual void SetId(const std::string &id)
        {
            _id = id;
        }
        // 获取消息的id
        virtual std::string Id()
        {
            return _id;
        }
        // 序列化,将当前的消息正文body序列化为字符串形式，留给派生类重写
        virtual std::string Serialization() = 0;
        // 反序列化，当对端收到序列化后body字符串形式消息，要想处理得先反序列成request类才能处理
        virtual bool Deserialization(const std::string &msg) = 0;
        // 检测该消息格式是否合法
        virtual bool Check()=0;
        virtual ~BaseMessage(){}
    protected:
        MTYPE _mtype;    // 消息的类型
        std::string _id; // 消息的id
    };
    class BaseBuffer
    {
    public:
        using ptr = std::shared_ptr<BaseBuffer>;
        // 获取缓冲区中可读大小，数据大小
        virtual size_t ReadableBytes() = 0;
        // 从缓冲区中获取4个字节的数据，但不移除
        virtual int32_t PeekInt32() = 0;
        // 从缓冲区中获取4个字节的数据，并且移除
        virtual int32_t ReadInt32() = 0;
        // 从缓冲区中移除4个字节数据，也就是将读指针往后弄懂4字节大小
        virtual void RetrieveInt32() = 0;
        // 将缓冲区中的取出指定长度的数据以string类型返回
        virtual std::string RetrieveAsString(size_t len) = 0;
    };
    /*Baseprotocol抽象的是应用层通信之间的解析协议，就是将缓冲区中的数据解析成一个完整的消息对象，并返回到外部
    然后提供发送消息之前的序列化接口*/
    // 提供了两个用于接收数据时进行处理的接口，一个用于发送数据时进行处理的接口.
    class BaseProtocol
    {
    public:
        using ptr = std::shared_ptr<BaseProtocol>;
        // 判断缓冲区中的数据是否够一个完整的消息
        virtual bool CanProcessed(const BaseBuffer::ptr &buf) = 0;
        // 如果够了，就让onMessage对缓冲区进行解析，获取一个完整的消息(字符串)，并让消息放序列形成BaseMessage类型
        virtual bool OnMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) = 0;
        // 当消息msg处理完毕，发送响应时，需要将响应进行反序列化
        virtual std::string Serialization(const BaseMessage::ptr &msg) = 0;
    };
    /*BaseConnection主要是对连接的抽象，主要有三个接口，发送数据，关闭连接，判断当前连接是否正常
    发送数据，主要是需要依靠BaseProtocol中的序列化接口将msg先序列化后，才能进行发送，所以是需要一个protocol对象的*/
    class BaseConnection
    {
    public:
        using ptr = std::shared_ptr<BaseConnection>;
        // 发送数据(需要依靠protocol对象中的序列化接口)
        virtual void Send(const BaseMessage::ptr &msg) = 0;
        virtual void Shutdown() = 0;
        virtual bool Connected() = 0;
    };
    
    // 连接建立成功时调用的回调函数类型
    using ConnectedCallback = std::function<void(BaseConnection::ptr &)>;
    // 连接断开时调用的回调函数类型
    using CloseCallback = std::function<void(BaseConnection::ptr &)>;
    // 来数据时调用的回调函数类型
    using OnMessageCallback = std::function<void(BaseConnection::ptr, BaseMessage::ptr &)>;
    /*BaseServer针对总体服务器抽象，主要提供了三个设置回调函数的接口以及启动服务器的接口*/
    class BaseServer
    {
    public:
        using ptr=std::shared_ptr<BaseServer>;
        // 三个回调函数的设置
        virtual void SetConnectedCallback(const ConnectedCallback &cb)
        {
            _cb_connected = cb;
        }
        virtual void SetCloseCallback(const CloseCallback &cb)
        {
            _cb_close = cb;
        }
        virtual void SetOnMessageCallback(const OnMessageCallback &cb)
        {
            _cb_onmessage = cb;
        }
        virtual void start() = 0;

    protected:
        ConnectedCallback _cb_connected;
        CloseCallback _cb_close;
        OnMessageCallback _cb_onmessage;
    };
    /*Baseclient也是一个Reactor模型， 也需要设置三个回调函数，以及其他操作：发起连接，发送数据，关闭连接，获取当前客户端的连接*/
    class BaseClient
    {
    public:
        using ptr=std::shared_ptr<BaseClient>;
        // 三个回调函数的设置
        virtual void SetConnectedCallback(const ConnectedCallback &cb)
        {
            _cb_connected = cb;
        }
        virtual void SetCloseCallback(const CloseCallback &cb)
        {
            _cb_close = cb;
        }
        virtual void SetOnMessageCallback(const OnMessageCallback &cb)
        {
            _cb_onmessage = cb;
        }
        //发起连接
        virtual void connect()=0;
        //发送数据
        virtual bool send(const BaseMessage::ptr&msg)=0;
        virtual void shutdown()=0;
        //判断当前连接的是否正常
        virtual bool connected()=0;
        //获取当前客户端的连接
        virtual BaseConnection::ptr& connection()=0;
    protected:
        ConnectedCallback _cb_connected;
        CloseCallback _cb_close;
        OnMessageCallback _cb_onmessage;
    };
}