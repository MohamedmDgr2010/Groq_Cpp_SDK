#include <types.h>

namespace Groq{

    // ====== Class Groq ==========
    Groq::Groq(std::string key){
        this->API_KEY=key;
        this->api=new httplib::SSLClient("api.groq.com");
        this->api->set_default_headers({
            {"Authorization", "Bearer " + key},
            {"Content-Type", "application/json"}
        });

        this->api->set_connection_timeout(10);
        this->api->set_read_timeout(30);
    }
 Chat& Groq::create(json messages, std::string model, int ID){
    if(ID == -1) ID = ++this->lastID;
    
    auto result = this->chats.emplace(
        std::piecewise_construct,
        std::forward_as_tuple(ID),
        std::forward_as_tuple(messages, model, this->api)
    );
    
    return result.first->second;
}
    Chat& Groq::operator[](int ID){
        return this->chats[ID];
    }
    void Groq::removeChat(int ID){
        this->chats.erase(ID);
    }
    Groq::~Groq(){
        delete this->api;
    }
    

    // ========= Class Chat =============
    Chat::Chat(json messages,std::string model,httplib::SSLClient* api){
        this->messages=messages;
        this->model=model;
        this->api=api;
    }
   Message Chat::send(Message msg){
    this->messages.push_back(json::parse(msg.dump()));

    json body_req = {
        {"model", this->model},
        {"messages", this->messages}
    };

    auto res = this->api->Post(
        "/openai/v1/chat/completions",
        body_req.dump(),
        "application/json"
    );

    if(res){
       // std::cout << "Status: " << res->status << std::endl;
        //std::cout << "Body: " << res->body << std::endl;  // ← أضف هذا
        
        json body = json::parse(res->body);
        auto msg_response = body["choices"][0]["message"];
        this->messages.push_back(msg_response);
        if(res->status != 200){
        std::string err = body["error"]["message"].get<std::string>();
        return Message("error", err);
    }
        return Message(
            msg_response["role"].get<std::string>(),
            msg_response["content"].get<std::string>()
        );

    }
    else{
        return Message("error", "Error: " + httplib::to_string(res.error()));
    }
}void Chat::stream(Message msg, std::function<void(std::string)> on_chunk){
    this->messages.push_back(json::parse(msg.dump()));

    json body_req = {
        {"model", this->model},
        {"messages", this->messages},
        {"stream", true}
    };

    std::string full_content = "";

    // ابنِ الـ Request يدوياً
    httplib::Request req;
    req.method = "POST";
    req.path = "/openai/v1/chat/completions";
    req.body = body_req.dump();
    req.set_header("Content-Type", "application/json");

    // ← هنا الـ content receiver
    req.content_receiver = [&](const char* data, size_t len, uint64_t, uint64_t) -> bool {
        std::string chunk(data, len);
        std::istringstream ss(chunk);
        std::string line;

        while(std::getline(ss, line)){
            if(line.size() < 6 || line.substr(0, 6) != "data: ") continue;
            std::string json_str = line.substr(6);
            if(json_str == "[DONE]") return true;

            try {
                json j = json::parse(json_str);
                auto delta = j["choices"][0]["delta"];
                if(delta.contains("content") && !delta["content"].is_null()){
                    std::string token = delta["content"].get<std::string>();
                    full_content += token;
                    on_chunk(token);
                }
            } catch(...) {}
        }
        return true;
    };

    httplib::Response res;
    httplib::Error err;
    this->api->send(req, res, err);

    if(err != httplib::Error::Success){
        on_chunk("\nError: " + httplib::to_string(err));
        return;
    }

    this->messages.push_back({{"role","assistant"},{"content",full_content}});
}
    Message Chat::operator<<(Message msg){return this->send(msg);}

    // ========== Class Message =============
    Message::Message(std::string role ,std::string content){
        this->role=role;
        this->content=content;
    }
    std::string Message::dump(int indent){
        return json({{"role",this->role},{"content",this->content}}).dump(indent);
    }
    std::string Message::getContent(){
        return this->content;
    }

}