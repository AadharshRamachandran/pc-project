#ifndef ___CRAWLER_CPP
#define ___CRAWLER_CPP
#include "Crawler.h"
void Crawler::initialize() {
	log.open("logs.txt");
	log<<"Crawler initialized"<<endl;
	ifstream lin("INPUT/initialLinks.txt");
	if(lin) {
		int n;
		lin>>n;
		string a;
		for(int i=0;i<n;i++) {
			lin>>a;
			if(a!="") linkQueue.push(a);
			else break;
		}
	} else {
		cout<<"Error reading file: \"initialLinks.txt\""<<endl;
		linkQueue.push("https://www.google.com");
	}
}
string Crawler::downloader(string url) {
	lock_guard<mutex> lock(downloadMutex);
	string html;
	if(url.substr(0,5)=="https") html=httpsDownloader(url);
	else html=httpDownloader(url);
	return html;
}
void Crawler::runCrawler() {
	log<<"Crawling with OpenMP"<<endl;
	#pragma omp parallel num_threads(maxThreads)
	{
		while(true) {
			if(pagesLimitReached.value()>0&&workingThreads.value()==0) break;
			string currentSite;
			bool hasSite=false;
			#pragma omp critical(linkQueuePop)
			{
				if(totalVisitedPages.value()<pagesLimit&&linkQueue.size()) {
					currentSite=linkQueue.pop();
					workingThreads.add(1);
					log<<currentSite<<endl;
					hasSite=true;
				}
			}
			if(!hasSite) {
				if(!linkQueue.size()&&workingThreads.value()==0) break;
				continue;
			}
			int th_no=totalVisitedPages.add(1);
			if(th_no>=pagesLimit) {
				pagesLimitReached.add(1);
				cout<<RED<<"~!!!pagesLimit Reached here.!!!~"<<C_END<<endl;
			}
			processUrl(currentSite,th_no);
			int activeThreads=workingThreads.add(-1);
			int workerId=omp_get_thread_num();
			cout<<BLUE<<"Worker "<<workerId<<" visit "<<th_no<<" finished, active: "<<activeThreads<<C_END<<endl;
		}
	}
	log<<"Crawling completed."<<endl<<endl;
}
void Crawler::showResults() {
	ofstream tout("OUTPUT/th_timings.csv");
	for(auto i:threadTimings) tout<<i[0]<<','<<i[1]<<','<<i[2]<<endl;
	tout.close();
	ofstream fout("OUTPUT/pagerank.csv");
	for(auto i:pageRank.value()) {
		fout<<i.first;
		for(auto link:i.second) fout<<","<<link;
		fout<<endl;
	}
	fout.close();
	string dashline="-----------------------------------------------------";
	cout<<endl;
	cout<<"Parameters:"<<endl;
	cout<<dashline<<endl;
	cout<<"Max Links from a website:"<<"\t"<<maxLinks<<endl;
	cout<<"Max pages downloaded:"<<"\t"<<pagesLimit<<endl;
	cout<<"Max threads working:"<<"\t"<<maxThreads<<endl;
	cout<<"Total visited pages:"<<"\t"<<totalVisitedPages.value()<<endl;
	cout<<dashline<<endl;
}
void Crawler::processUrl(const string& url,int th_no) {
	int workerId=omp_get_thread_num();
	auto t1=_now;
	string html=downloader(url);
	auto t2=_now;
	double d_Time=chrono::duration_cast<chrono::microseconds>(t2-t1).count();
	cout<<CYAN<<"Worker "<<workerId<<" visit "<<th_no<<" has downloaded files."<<C_END<<endl;
	t1=_now;
	set<string> linkedSites=getLinks(html,maxLinks);
	t2=_now;
	double p_Time=chrono::duration_cast<chrono::microseconds>(t2-t1).count();
	cout<<CYAN<<"Worker "<<workerId<<" visit "<<th_no<<" has extracted links."<<C_END<<endl;
	t1=_now;
	string currDomain=getDomain(url);
	bool limitReached=pagesLimitReached.value()>0;
	for(const auto& link:linkedSites) {
		if(!discoveredSites.get(link)) {
			discoveredSites.inc(link);
			if(!limitReached) {
				linkQueue.push(link);
				pageRank.add(currDomain,getDomain(link));
			}
		}
	}
	t2=_now;
	double u_Time=chrono::duration_cast<chrono::microseconds>(t2-t1).count();
	cout<<CYAN<<"Worker "<<workerId<<" visit "<<th_no<<" has updated shared var."<<C_END<<endl;
	{
		lock_guard<mutex> lock(timingsMutex);
		threadTimings.push_back(vector<double>{d_Time,p_Time,u_Time});
	}
	cout<<BLUE<<"Worker "<<workerId<<" visit "<<th_no<<" finished."<<C_END<<endl;
}
#endif
