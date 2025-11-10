#include<iostream>
#include<string.h>
#include<fstream>
#include<netdb.h>
#include<unistd.h>
#include<netdb.h>
#include<openssl/ssl.h>
using namespace std;
#define MAX_FILE_SIZE 256*1024
#define PACKET_SIZE 1024
string httpDownloader(string);
string httpsDownloader(string);
string getHostnameFromUrl(string);
string getHostPathFromUrl(string);
string httpDownloader(string url)
{
	int sock,port=80;
	string path=getHostPathFromUrl(url);
	string hostname=getHostnameFromUrl(url);
	struct hostent *host;
	struct sockaddr_in server_addr;
	host=gethostbyname(hostname.c_str());
	if(host==NULL||host->h_addr==NULL)
	return "Error getting DNS info!";
	if((sock=socket(AF_INET,SOCK_STREAM,0))==-1)
	return "Cannot create socket!";
	bzero(&server_addr,sizeof(server_addr));
	server_addr.sin_family=AF_INET;
	server_addr.sin_port=htons(port);
	server_addr.sin_addr=*((struct in_addr*)host->h_addr);
	bzero(&(server_addr.sin_zero),8);
	if(connect(sock,(struct sockaddr *)&server_addr,sizeof(struct sockaddr))==-1)
	return "Socket Connection failed.";
	string send_data="GET "+path+" HTTP/1.1\r\nHOST:"+hostname+"\r\nConnection: Close\r\n\r\n";
	if(send(sock,send_data.c_str(),strlen(send_data.c_str()),0)<0)
	return "Send Request Failed.";
	char recv_data[PACKET_SIZE];
	int totalBytesRead=0;
	string Response="";
	while (true)
	{
		bzero(recv_data,sizeof(recv_data));
		int bytesRead=recv(sock,recv_data,sizeof(recv_data),0);
		if(bytesRead>0)
		{
			Response+=string(recv_data);
			totalBytesRead+=bytesRead;
			if(Response.size()>MAX_FILE_SIZE)
			{
				Response="";
				break;
			}
		}
		else
		break;
	}
	close(sock);
	return Response;
}
string getHostnameFromUrl(string url)
{
	int offset=0;
	offset=offset==0&&url.compare(0,8,"https://")==0?8:offset;
	offset=offset==0&&url.compare(0,7,"http://")==0?7:offset;
	size_t pos=url.find("/",offset);
	string domain=url.substr(offset,(pos==string::npos?url.length():pos)-offset);
	return domain;
}
string getHostPathFromUrl(string url)
{
	int offset=0;
	offset=offset==0&&url.compare(0,8,"https://")==0?8:offset;
	offset=offset==0&&url.compare(0,7,"http://")==0?7:offset;
	size_t pos=url.find("/",offset);
	string path=pos==string::npos?"/":url.substr(pos);
	pos=path.find_first_not_of('/');
	if(pos==string::npos)
	path="/";
	else
	path.erase(0,pos-1);
	return path;
}
string httpsDownloader(string url)
{
	int sock,port=443;
	string path=getHostPathFromUrl(url);
	string hostname=getHostnameFromUrl(url);
	cout<<"hostname: "<<hostname<<endl;
	cout<<"path: "<< path<<endl;
	struct hostent *host;
	struct sockaddr_in server_addr;
	host=gethostbyname(hostname.c_str());
	if (host==NULL||host->h_addr==NULL)
	return "Error getting DNS info!";
	if((sock=socket(AF_INET,SOCK_STREAM,0))==-1)
	return "Cannot create socket!";
	bzero(&server_addr,sizeof(server_addr));
	server_addr.sin_family=AF_INET;
	server_addr.sin_port=htons(port);
	server_addr.sin_addr=*((struct in_addr *)host->h_addr);
	bzero(&(server_addr.sin_zero),8);
	if(connect(sock,(struct sockaddr *)&server_addr,sizeof(struct sockaddr))==-1)
	return "Socket Connection failed.";
	SSL_load_error_strings();
	SSL_CTX *ssl_ctx=SSL_CTX_new(SSLv23_client_method());
	SSL_library_init();
	SSL *conn=SSL_new(ssl_ctx);
	SSL_set_fd(conn, sock);
	int err=SSL_connect(conn);
	if(err!=1)
	return "SSL_connect() failed.";
	string getRequest="GET "+path+" HTTP/1.1\r\n"+"Host: "+hostname+"\r\n"+"Connection: close\r\n\r\n";
	char tempBuff[10000];
	strcpy(tempBuff,getRequest.c_str());
	int writeRet=SSL_write(conn,tempBuff,getRequest.size());
	if(writeRet<0)
	return "Send Request Failed.";
	string httpResponse="";
	char ptr[PACKET_SIZE];
	int totalBytesRead=0;
	int bytesRead;
	do
	{
		bytesRead=SSL_read(conn,ptr,sizeof(ptr)/sizeof(ptr[0]));
		totalBytesRead+=bytesRead;
		httpResponse+=string(ptr);
		if(httpResponse.size()>MAX_FILE_SIZE)
		{
			httpResponse="";
			break;
		}
	} 
    while (bytesRead);
	SSL_shutdown(conn);
	SSL_free(conn);
	close(sock);
	return httpResponse;
}