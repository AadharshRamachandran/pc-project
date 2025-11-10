#include<iostream>
#include<mutex>
using namespace std;
class int_ts {
	int num=0;
	mutable mutex mtx;
public:
	int_ts()=default;
	void assign(int a) {
		lock_guard<mutex> guard(mtx);
		num=a;
	}
	int value() {
		lock_guard<mutex> guard(mtx);
		return num;
	}
	int add(int x) {
		lock_guard<mutex> guard(mtx);
		num+=x;
		return num;
	}
};
