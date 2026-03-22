#define TYPES_H
#ifdef TYPES_H
#define CPPHTTPLIB_OPENSSL_SUPPORT
#include <httplib.h>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include <map>

namespace Groq{
using json=nlohmann::json;
class Groq;
class Chat;
class Message;

class Groq{
    private:
        std::string API_KEY;
        httplib::SSLClient* api;
        int lastID;
    public:
        Groq(std::string key);// t
        ~Groq();
        Chat& create(json messages,std::string model,int ID=-1);// t
        void removeChat(int ID);
        std::map<int,Chat> chats;
        Chat& operator[](int ID);
           

};
class Chat{
    private:
        httplib::SSLClient* api;
        json messages;
        std::string model;
    public:
    
         Chat() = default;
        Chat(json messages,std::string model,httplib::SSLClient* api);// t
        Message send(Message msg); // t
        Message operator<<(Message msg);// t
        void stream(Message msg, std::function<void(std::string)> on_chunk);
        
        
        
};
class Message{
    private:
        std::string role;
        std::string content;
    public:
        Message(std::string role,std::string content);//t
        std::string getContent();// t
        std::string dump(int indent=4);// t

};

}// namespace Groq
#endif // TYPES_H