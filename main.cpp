#include <iostream>
#include <map>
#include <list>
#include <functional>
#include<algorithm>
#include<set>
#include<string>
using namespace std;

enum class Side {Buy, Sell};

struct Order {
    int id;
    Side side;
    long long price;
    int quantity;
    int time;
};

struct Locator {
    Side side;
    long long price;
    list<Order>::iterator pos;
};

class OrderBook {
private:
    map<long long, list<Order>, greater<long long>> bids;
    map<long long, list<Order>> asks;
    set<int>usedIds;
    map<int, Locator> index;
    int nextTime = 0;

    string sideName(Side s) const{
        return s == Side::Buy ? "BUY" : "SELL";
    }

    void printTrade(int buyId, int sellId , long long price,int quantity) const {
        cout<<"TRADE buy="<<buyId<<" sell="<<sellId<<" price="<<price<<" qty="<<quantity<<"\n";
    }

    void matchBuy(Order &incoming) {
        while (incoming.quantity>0&& !asks.empty()) {
            auto it = asks.begin();
            long long price = it->first;
            if (price>incoming.price) {
                break;
            }
            list<Order> &level= it->second;
            Order &rest = level.front();
            int traded = min(rest.quantity, incoming.quantity);
            printTrade(incoming.id, rest.id,price,traded);
            rest.quantity -= traded;
            incoming.quantity -= traded;
            if (rest.quantity==0) {
                cout<<"FILLED id="<<rest.id<<"\n";
                index.erase(rest.id);
                level.pop_front();
            }
            if (level.empty()) {
                asks.erase(it);
            }
        }
    }
    void matchSell(Order &incoming) {
        while (incoming.quantity>0&& !bids.empty()) {
            auto it = bids.begin();
            long long price = it->first;
            if (price<incoming.price) {
                break;
            }
            list<Order> &level= it->second;
            Order &rest = level.front();
            int traded = min(rest.quantity, incoming.quantity);
            printTrade(rest.id, incoming.id,price,traded);
            incoming.quantity -= traded;
            rest.quantity -= traded;
            if (rest.quantity==0) {
                cout<<"FILLED id="<<rest.id<<"\n";
                index.erase(rest.id);
                level.pop_front();
            }
            if (level.empty()) {
                bids.erase(it);
            }
        }
    }

public:
    void addLimit (int id, Side side, long long price, int quantity) {
        if (quantity<=0){
            cout<< "REJECTED id=" << id << " reason=bad_quantity"<<"\n";
        return;}
        else if (price<=0) {
            cout<< "REJECTED id=" << id << " reason=bad_price"<<"\n";
        return;}
        else if (usedIds.count(id)==1) {
            cout<< "REJECTED id=" << id << " reason=duplicate_id"<<"\n";
        return;}
        else {
            cout<<"ACCEPTED id="<<id<<" side="<<sideName(side)<<" price="<<price<<" qty="<<quantity<<"\n";
            Order incoming = {id, side, price, quantity, nextTime};
            nextTime++;
            usedIds.insert(id);
            if (Side::Buy == side) {
                matchBuy(incoming);
            }
            else {
                matchSell(incoming);
            }
            if (incoming.quantity>0) {
                cout<<"RESTING id="<<incoming.id<<" price="<<incoming.price<<" qty="<<incoming.quantity<<"\n";
                if (Side::Buy == side) {
                    bids[price].push_back(incoming);
                    auto pos =prev(bids[price].end());
                    index[id] = {side, price,pos};
                }
                else {
                    asks[price].push_back(incoming);
                    auto pos =prev(asks[price].end());
                    index[id] = {side, price,pos};
                }
            }
            else {
                cout<<"FILLED id="<<incoming.id<<"\n";
            }
        }

    }
    void printBook() const {
        cout<<"ASKS\n";
        for (const auto&[price,level] : asks) {
            cout<<price<<":";
            for (const auto& o : level) {
                cout<<" "<<o.quantity;
            }
            cout<<"\n";
        }
        cout<<"BIDS\n";
        for (const auto &[price, level] : bids) {
            cout<<price<<":";
            for (const Order &o: level) {
                cout<<" "<<o.quantity;
            }
            cout<<"\n";
        }
    }
    void cancel(int id) {
        auto it = index.find(id);
        if (it == index.end()) {
            cout << "REJECTED id=" << id << " reason=unknown_id\n";
            return;
        }
        Side side= it->second.side ;
        if (Side::Buy == side) {
            bids[it->second.price].erase(it->second.pos);
            if (bids[it->second.price].empty()) {
                bids.erase(it->second.price);
            }
        }
        else {
            asks[it->second.price].erase(it->second.pos);
            if (asks[it->second.price].empty()) {
                asks.erase(it->second.price);
            }
        }
        index.erase(id);
        cout<<"CANCELLED id="<<id<<"\n";
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    OrderBook book;
    string cmd;
    int id, quantity;
    long long price;
    while (cin>>cmd) {
        if (cmd =="BUY" || cmd=="SELL") {
            Side side = cmd=="BUY" ? Side::Buy : Side::Sell;
            cin>>id>>price>>quantity;
            book.addLimit(id, side, price, quantity);
        }
        else if (cmd=="CANCEL") {
            cin>>id;
            book.cancel(id);
        }
       else if (cmd =="PRINT") {
            book.printBook();
        }
        else {
            cout<<"UNKNOWN_COMMAND "<<cmd<<"\n";
        }
    }
return 0;
}