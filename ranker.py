import os
import random
import re
import sys
import csv
import math
DAMPING=0.85
SAMPLES=10000
def main():
    if len(sys.argv)!=2:
        sys.exit("Usage: python ranker.py [FLAG]")
    flag=sys.argv[1]
    corpus=read()
    if not corpus:
        print("No crawl data found in OUTPUT/pagerank.csv. Run the crawler before ranking.")
        return
    if flag=="-n":
        display_rankings(
            "Domain Name rankings using counter",
            counter_ranker(corpus),
            value_header="Outgoing links"
        )
    elif flag=="-sp":
        display_rankings(
            f"Domain Name ranking using PageRank: Sampling (n = {SAMPLES})",
            sample_pagerank(corpus,DAMPING,SAMPLES),
        )
    elif flag=="-ip":
        display_rankings(
            "Domain Name ranking using PageRank: Iteration",
            iterate_pagerank(corpus,DAMPING),
        )
    elif flag=="-hits":
        authority,hubs=hits_ranker(corpus)
        display_rankings(
            "Domain Name ranking using HITS (Authority Scores)",
            authority,
            value_header="Authority"
        )
        display_rankings(
            "Domain Name ranking using HITS (Hub Scores)",
            hubs,
            value_header="Hub"
        )
    elif flag=="-ec":
        display_rankings(
            "Domain Name ranking using Eigenvector Centrality",
            eigenvector_centrality(corpus),
            value_header="Centrality"
        )
    else:
        sys.exit("Usage: python ranker.py [FLAG]")
def read():
    pages=dict()
    with open("OUTPUT/pagerank.csv", "r") as csv_file:
        csv_reader=csv.reader(csv_file)
        for row in csv_reader:
            pages[row[0]]=set(x for x in row[1:])
    return pages
def counter_ranker(corpus):
    counter=dict()
    keys=list(corpus.keys())
    for x in keys:
        counter[x]=0
    for x in keys:
        for link in corpus[x]:
            counter[x]+=1
    return counter


def display_rankings(title, ranks, value_header="Rank"):
    print("-"*60)
    print(f"  {title}")
    print("-"*60)
    print()
    print("................................................")
    print(f"  Domain Name\t\t\t {value_header}")
    print("................................................")
    print()
    sorted_items = sorted(ranks.items(), key=lambda item: item[1], reverse=True)
    for idx,(page,value) in enumerate(sorted_items, start=1):
        padding = " " * max(1, 40 - len(page))
        print(f"{idx}.  {page}{padding}{value}")
    print("-"*60)

def transition_model(corpus,page,damping_factor):
    ans=dict()
    n=len(corpus[page])
    m=len(corpus.keys())
    for x in corpus.keys():
        if (x in corpus[page]):
            ans[x]=((damping_factor*(1/n))+((1-damping_factor)*(1/m)))
        else:
            ans[x]=((1-damping_factor)*(1/m))
    return ans


def sample_pagerank(corpus,damping_factor,n):
    x=random.choices([x for x in corpus.keys()])[0]
    pagerrank=dict()
    for key in corpus.keys():
        pagerrank[key]=0
    pagerrank[x]+=(1/n)
    for i in range(1,n):
        model=transition_model(corpus,x,damping_factor)
        keys=list(model.keys())
        probability=list(model.values())
        x=random.choices(keys,weights=probability)[0]
        pagerrank[x]+=(1/n)
    return pagerrank

def iterate_pagerank(corpus,damping_factor):
    pagerrank=dict()
    n=len(corpus.keys())
    s=set()
    for x in corpus.keys():
        pagerrank[x]=1/n
        s.add(x)
    thru=dict()
    for x in s:
        temp=set()
        for t in s:
            if (x in corpus[t]):
                temp.add(t)
        thru[x]=temp 
    while(1):
        before=[pagerrank[v] for v in pagerrank.keys()]
        for x in s:
            belong=thru[x]
            pg=0
            for v in belong:
                pg+=(pagerrank[v]/len(corpus[v]))
            pg=pg*damping_factor
            pg+=((1-damping_factor)/n)
            pagerrank[x]=pg
        if (nochange(before,[pagerrank[v] for v in pagerrank.keys()])):
            break
    return pagerrank

def nochange(before,new):
    n=len(before)
    count=0
    for i in range(n):
        if(abs(before[i]-new[i])<=0.001):
            count+=1
    if(count==n):
        return 1
    else:
        return 0  


def hits_ranker(corpus, max_iter=100, tol=1e-6):
    nodes = list(corpus.keys())
    adjacency = {node: {link for link in links if link in corpus} for node, links in corpus.items()}
    incoming = {node: set() for node in nodes}
    for src, targets in adjacency.items():
        for dst in targets:
            incoming[dst].add(src)

    hub = {node: 1.0 for node in nodes}
    auth = {node: 1.0 for node in nodes}

    def normalize(scores):
        norm = math.sqrt(sum(value * value for value in scores.values()))
        if norm == 0:
            return scores
        return {node: value / norm for node, value in scores.items()}

    for _ in range(max_iter):
        new_auth = {}
        for node in nodes:
            new_auth[node] = sum(hub[nb] for nb in incoming[node])
        new_auth = normalize(new_auth)

        new_hub = {}
        for node in nodes:
            new_hub[node] = sum(new_auth[nb] for nb in adjacency[node])
        new_hub = normalize(new_hub)

        diff_auth = max(abs(new_auth[node] - auth[node]) for node in nodes)
        diff_hub = max(abs(new_hub[node] - hub[node]) for node in nodes)
        auth, hub = new_auth, new_hub
        if max(diff_auth, diff_hub) < tol:
            break

    return auth, hub


def eigenvector_centrality(corpus, max_iter=100, tol=1e-6):
    nodes = list(corpus.keys())
    incoming = {node: set() for node in nodes}
    for src, targets in corpus.items():
        filtered = {dst for dst in targets if dst in corpus}
        for dst in filtered:
            incoming[dst].add(src)

    centrality = {node: 1.0 for node in nodes}

    def normalize(scores):
        norm = math.sqrt(sum(value * value for value in scores.values()))
        if norm == 0:
            return scores
        return {node: value / norm for node, value in scores.items()}

    for _ in range(max_iter):
        new_scores = {}
        for node in nodes:
            new_scores[node] = sum(centrality[src] for src in incoming[node])
        new_scores = normalize(new_scores)

        diff = max(abs(new_scores[node] - centrality[node]) for node in nodes)
        centrality = new_scores
        if diff < tol:
            break

    return centrality
if __name__ == "__main__":
    main()