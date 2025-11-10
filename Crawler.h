#ifndef ___CRAWLER_H
#define ___CRAWLER_H
#include <iostream>
#include <fstream>
#include <string>
#include <queue>
#include <map>
#include <set>
#include <vector>
#include <mutex>
#include <chrono>
#include <omp.h>
#include <sys/stat.h>
#include <unistd.h>
#include "headers/downloaders.h"
#include "headers/getLinks.h"
#include "headers/getDomain.h"
#include "thread_safe/int_ts.cpp"
#include "thread_safe/map_ts.cpp"
#include "thread_safe/queue_ts.cpp"
#define _now high_resolution_clock::now()
using namespace std;
using namespace std::chrono;
#define RED "\033[31m"	 
#define CYAN "\033[36m"	 
#define GREEN "\033[32m" 
#define BLUE "\033[34m"	
#define C_END "\033[0m"
class Crawler
{
public:
	ofstream log;
	int_ts workingThreads; 
	int_ts pagesLimitReached;
	int_ts totalVisitedPages;
	vector<vector<double>>threadTimings;
	mutable mutex timingsMutex;
	mutable mutex downloadMutex;
	int maxLinks=1000;
	int pagesLimit=100;
	int maxThreads=10;
	queue_ts linkQueue;
	map_ts<string, bool>discoveredSites;
	map_ts<string, set<string>>pageRank;
	Crawler()
	{
		totalVisitedPages.assign(0);
		workingThreads.assign(0);
		pagesLimitReached.assign(0);
	}
	~Crawler()
	{
		log<<"current queue size: "<<linkQueue.size()<<endl;
		log.close();
	}
	void initialize();
	string downloader(string url);
	void parseFile(string filename);
	void runCrawler();
	void showResults();
	void processUrl(const string& url, int th_no);
} myCrawler;
#endif