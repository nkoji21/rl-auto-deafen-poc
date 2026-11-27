#include <windows.h>
#include <winhttp.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <string>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
using json=nlohmann::json;
constexpr auto id="1575879967240102008";
struct Header { uint32_t op,size; };
struct Pipe { HANDLE h=INVALID_HANDLE_VALUE; ~Pipe(){if(h!=INVALID_HANDLE_VALUE) CloseHandle(h);} };
struct Http { HINTERNET h; ~Http(){if(h) WinHttpCloseHandle(h);} };
void check(bool ok,const char* msg){if(!ok) throw std::runtime_error(msg);}
bool transfer(HANDLE h,void* p,DWORD n,bool write){
 auto b=static_cast<char*>(p);
 while(n){DWORD done=0; if(!(write?WriteFile(h,b,n,&done,nullptr):ReadFile(h,b,n,&done,nullptr))||!done)return false; b+=done;n-=done;}return true;
}
void send(HANDLE h,uint32_t op,std::string s){
 Header head{op,static_cast<uint32_t>(s.size())};
 check(transfer(h,&head,sizeof(head),true)&&transfer(h,s.data(),head.size,true),"IPC write failed");
}
json receive(HANDLE h,const std::string& nonce){
 for(int i=0;i<1200;++i){
 DWORD available=0;check(PeekNamedPipe(h,nullptr,0,nullptr,&available,nullptr),"IPC disconnected");
 if(available<sizeof(Header)){Sleep(100);continue;}
 Header head{};check(transfer(h,&head,sizeof(head),false)&&head.size<=1048576,"Invalid IPC frame");
 std::string s(head.size,'\0');check(transfer(h,s.data(),head.size,false),"IPC read failed");
 if(head.op==3){send(h,4,s);continue;}
 check(head.op==1,"Discord closed IPC");
 auto j=json::parse(s);
 if(nonce.empty()?(j.contains("evt")&&j["evt"]=="READY"):(j.contains("nonce")&&j["nonce"]==nonce)){
 if(j.contains("evt")&&j["evt"]=="ERROR"){auto d=j.value("data",json::object());throw std::runtime_error("RPC error "+std::to_string(d.value("code",0))+": "+d.value("message","unknown"));}
 return j;
 }
 }throw std::runtime_error("RPC timeout");
}
json rpc(HANDLE h,std::string cmd,json args){
 static int seq=0;auto nonce=std::to_string(++seq);
 std::cout<<"RPC: "<<cmd<<std::endl;
 send(h,1,json{{"cmd",cmd},{"args",args},{"nonce",nonce}}.dump());auto reply=receive(h,nonce);check(reply.contains("data"),"RPC response missing data");return reply.at("data");
}
std::string encode(const std::string& s){
 const char* hex="0123456789ABCDEF";std::string out;
 for(unsigned char c:s){if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')out+=c;else{out+='%';out+=hex[c>>4];out+=hex[c&15];}}return out;
}
json exchange(const std::string& code,const std::string& secret){
 Http session{WinHttpOpen(L"RL Auto Deafen PoC",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};check(session.h,"WinHttpOpen failed");
 Http conn{WinHttpConnect(session.h,L"discord.com",INTERNET_DEFAULT_HTTPS_PORT,0)};check(conn.h,"WinHttpConnect failed");
 Http req{WinHttpOpenRequest(conn.h,L"POST",L"/api/v10/oauth2/token",nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};check(req.h,"WinHttpOpenRequest failed");
 DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;check(WinHttpSetOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)),"Redirect policy failed");
 std::string body="grant_type=authorization_code&client_id="+std::string(id)+"&client_secret="+encode(secret)+"&code="+encode(code);
 check(WinHttpSendRequest(req.h,L"Content-Type: application/x-www-form-urlencoded\r\n",-1L,body.data(),static_cast<DWORD>(body.size()),static_cast<DWORD>(body.size()),0)&&WinHttpReceiveResponse(req.h,nullptr),"Token request failed");
 DWORD status=0,size=sizeof(status);check(WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr),"HTTP status unavailable");
 std::string response;char buf[4096];DWORD n=0;
 do{check(WinHttpReadData(req.h,buf,sizeof(buf),&n),"Token response failed");response.append(buf,n);check(response.size()<1048576,"Token response too large");}while(n);
 auto j=json::parse(response,nullptr,false);
 if(status!=200){std::cerr<<"Token exchange HTTP "<<status;if(j.is_object()&&j.contains("error")&&j["error"].is_string())std::cerr<<" "<<j["error"].get<std::string>();std::cerr<<"\n";throw std::runtime_error("Token exchange rejected");}
 check(j.is_object()&&j.contains("access_token"),"Missing access token");return j;
}
int main(int argc,char** argv){
 try{
 std::string action=argc==2?argv[1]:"--status";
 check(action=="--status"||action=="--deafen"||action=="--undeafen"||action=="--authorize","Usage: --status | --deafen | --undeafen | --authorize");
 const char* secret=std::getenv("DISCORD_CLIENT_SECRET");check(action=="--authorize"||(secret&&*secret),"Set DISCORD_CLIENT_SECRET first");
 Pipe p;for(int i=0;i<10;++i){auto path="\\\\.\\pipe\\discord-ipc-"+std::to_string(i);p.h=CreateFileA(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);if(p.h!=INVALID_HANDLE_VALUE)break;}
 check(p.h!=INVALID_HANDLE_VALUE,"Discord IPC not found");
 send(p.h,0,json{{"v",1},{"client_id",id}}.dump());receive(p.h,"");std::cout<<"READY received\n";
 auto auth=rpc(p.h,"AUTHORIZE",{{"client_id",id},{"response_type","code"},{"scopes",{"rpc","rpc.voice.read","rpc.voice.write"}}});
 check(auth.contains("code")&&auth["code"].is_string(),"Missing authorization code");std::cout<<"AUTHORIZE succeeded\n";
 if(action=="--authorize")return 0;
 auto token=exchange(auth["code"].get<std::string>(),secret);std::cout<<"Token exchange succeeded\n";
 rpc(p.h,"AUTHENTICATE",{{"access_token",token.at("access_token")}});std::cout<<"AUTHENTICATE succeeded\n";
 auto settings=rpc(p.h,"GET_VOICE_SETTINGS",json::object());bool before=settings.at("deaf").get<bool>();
 std::cout<<"Before: "<<(before?"deafened":"undeafened")<<"\n";
 if(action=="--status")return 0;
 bool desired=action=="--deafen";if(before==desired){std::cout<<"Already in desired state\n";return 0;}
 rpc(p.h,"SET_VOICE_SETTINGS",{{"deaf",desired}});
 auto after=rpc(p.h,"GET_VOICE_SETTINGS",json::object()).at("deaf").get<bool>();
 std::cout<<"After: "<<(after?"deafened":"undeafened")<<"\n";return after==desired?0:3;
 }catch(const json::exception& e){std::cerr<<"Unexpected JSON response (redacted), exception id="<<e.id<<"\n";return 2;}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 2;}
}
