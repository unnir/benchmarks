#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
struct Network {
    struct Gate { unsigned a,b; };
    std::vector<unsigned> outputs;
    std::vector<Gate> gates;
    std::vector<uint64_t> lit;
    explicit Network(const char* path) {
        std::ifstream in(path,std::ios::binary);
        std::string kind;
        unsigned nodes,inputs,latches,out,count;
        if (!(in>>kind>>nodes>>inputs>>latches>>out>>count) || kind!="aig" || inputs!=24 || out!=25 || latches || nodes!=inputs+count)
            throw std::runtime_error("unexpected AIG header");
        for(unsigned i=0,x;i<out;i++){in>>x; outputs.push_back(x);}
        if(in.get()!='\n') throw std::runtime_error("expected binary gate section");
        auto delta=[&](){ unsigned v=0;
            for(unsigned s=0;s<32;s+=7){int c=in.get(); if(c<0)break;
                v|=unsigned(c&127)<<s; if(!(c&128))return v;}
            throw std::runtime_error("invalid delta"); };
        for(unsigned i=0;i<count;i++){
            unsigned lhs=2*(inputs+1+i), a=lhs-delta(), b=a-delta();
            if(a>=lhs || b>a) throw std::runtime_error("non-topological AIG");
            gates.push_back({a,b});}
        lit.resize(2*(nodes+1));lit[1]=~uint64_t(0);
    }
    void evaluate(unsigned base){
        static const auto mask=[](){std::array<uint64_t,6> r{};
            for(unsigned j=0;j<6;j++)for(unsigned k=0;k<64;k++)
                r[j]|=uint64_t((k>>j)&1)<<k;
            return r;}();
        unsigned idx=2;
        for(unsigned j=0;j<24;j++){
            uint64_t v=j<6?mask[j]:-uint64_t((base>>j)&1);
            lit[idx++]=v;lit[idx++]=~v;}
        for(auto g:gates){uint64_t v=lit[g.a]&lit[g.b];lit[idx++]=v;lit[idx++]=~v;}
    }
};
int main(int argc,char** argv){
    if(argc!=3)return 2;
    Network ref(argv[1]),cand(argv[2]);
    for(unsigned base=0;base<(1u<<24);base+=64){
        ref.evaluate(base);cand.evaluate(base);
        for(unsigned i=0;i<25;i++){
            auto diff=ref.lit[ref.outputs[i]]^cand.lit[cand.outputs[i]];
            if(diff){std::cerr<<"Mismatch at input "<<base+__builtin_ctzll(diff)<<" output "<<i<<"\n";return 1;}
        }}
    std::cout<<"PASS 16777216 inputs, 25 outputs, 419430400 exact bit comparisons\n";
}
