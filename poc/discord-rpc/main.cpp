#include <windows.h>
#include <iostream>
#include <string>
#include <cstdint>
struct Header { uint32_t op, size; };
bool transfer(HANDLE h, void* p, DWORD n, bool write) {
    auto b = static_cast<char*>(p);
    while (n) {
        DWORD done = 0;
        BOOL ok = write ? WriteFile(h,b,n,&done,nullptr) : ReadFile(h,b,n,&done,nullptr);
        if (!ok || !done) return false;
        b += done; n -= done;
    }
    return true;
}
bool send(HANDLE h, uint32_t op, std::string s) {
    Header head{op,static_cast<uint32_t>(s.size())};
    return transfer(h,&head,sizeof(head),true) && transfer(h,s.data(),head.size,true);
}
bool receive(HANDLE h) {
    for (int i=0;i<600;++i) {
        DWORD available=0;
        if (!PeekNamedPipe(h,nullptr,0,nullptr,&available,nullptr)) return false;
        if (available >= sizeof(Header)) {
            Header head{};
            if (!transfer(h,&head,sizeof(head),false) || head.size > 1048576) return false;
            std::string s(head.size,'\0');
            if (!transfer(h,s.data(),head.size,false)) return false;
            if (s.find("\"code\"") != std::string::npos && s.find("\"AUTHORIZE\"") != std::string::npos && s.find("\"ERROR\"") == std::string::npos) std::cout << "AUTHORIZE response received (redacted)" << std::endl;
            else if (s.find("\"READY\"") != std::string::npos) std::cout << "READY received" << std::endl;
            else std::cout << "Received opcode=" << head.op << " " << s << std::endl;
            if (head.op==3) { if (!send(h,4,s)) return false; continue; }
            return head.op==1;
        }
        Sleep(100);
    }
    std::cerr << "Response timeout\n"; return false;
}
int main(int argc,char** argv) {
    HANDLE h=INVALID_HANDLE_VALUE;
    for(int i=0;i<10;++i) {
        std::string path="\\\\.\\pipe\\discord-ipc-"+std::to_string(i);
        h=CreateFileA(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
        if(h!=INVALID_HANDLE_VALUE) { std::cout<<"Connected: "<<path<<std::endl; break; }
    }
    if(h==INVALID_HANDLE_VALUE) { std::cerr<<"Discord IPC not found\n"; return 1; }
    bool ok=send(h,0,R"({"v":1,"client_id":"1575879967240102008"})") && receive(h);
    if(ok) {
        bool auth=argc==2 && std::string(argv[1])=="--authorize";
        ok=send(h,1,auth ? R"({"cmd":"AUTHORIZE","args":{"client_id":"1575879967240102008","redirect_uri":"http://127.0.0.1:8765/callback","scopes":["rpc","rpc.voice.read","rpc.voice.write"]},"nonce":"authorize-1"})" : R"({"cmd":"GET_VOICE_SETTINGS","args":{},"nonce":"voice-1"})") && receive(h);
    }
    CloseHandle(h);
    return ok?0:2;
}
