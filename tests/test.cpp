#include <types.h>

std::string getEnv(const std::string& var) {
    char* val = std::getenv(var.c_str());
    return val == NULL ? "" : val;
}
int main(){
   try{ Groq::Groq app(getEnv("AI_KEY"));
    std::string username;
    std::getline(std::cin,username);
    Groq::Chat chat=app.create({
        {
            {"role","system"},{"content","Your name is Wansah-AI"}
        },
        {
            {"role","system"},{"content","Client's name is "+username}
        }
        },"llama-3.3-70b-versatile");
    std::string user_msg;
    while(user_msg!="exit"){
        std::cout<<"You: ";
        std::getline(std::cin,user_msg);
        std::cout<<"Wansah-AI: ";
        chat.stream(Groq::Message("user",user_msg),[](std::string token){
            std::cout<<token;
        });
        std::cout<<std::endl;
    }

}
    catch(nlohmann::json::exception e){
        std::cout<<"error: "<<e.what()<<"\n";
    }
    catch(std::exception e){
        std::cout<<"error: "<<e.what()<<"\n";
    }
    
    
}   