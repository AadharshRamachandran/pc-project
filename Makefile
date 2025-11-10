maxlinks := 100
pagelimit := 100
rankerFlag := -sp
all_targets := compile run plots ranker clean

all: $(all_targets)

compile:
	@mkdir -p OUTPUT
	@clear
	@echo "Compiling file..."
	g++ -std=c++14 main.cpp -o _crawler -lssl -lcrypto -fopenmp -w

run:
	@echo "Running..."
	./_crawler $(maxlinks) $(pagelimit) 1
	./_crawler $(maxlinks) $(pagelimit) 10
	./_crawler $(maxlinks) $(pagelimit) 20
	./_crawler $(maxlinks) $(pagelimit) 30
	./_crawler $(maxlinks) $(pagelimit) 40
	./_crawler $(maxlinks) $(pagelimit) 50
	./_crawler $(maxlinks) $(pagelimit) 60
	./_crawler $(maxlinks) $(pagelimit) 70
	./_crawler $(maxlinks) $(pagelimit) 80
	./_crawler $(maxlinks) $(pagelimit) 90
	./_crawler $(maxlinks) $(pagelimit) 100

plots:
	@mkdir -p OUTPUT
	python3 th_timings.py 1
	python3 th_timings.py 10
	python3 th_timings.py 20
	python3 th_timings.py 30
	python3 th_timings.py 40
	python3 th_timings.py 50
	python3 th_timings.py 60
	python3 th_timings.py 70
	python3 th_timings.py 80
	python3 th_timings.py 90
	python3 th_timings.py 100

ranker:
	python3 ranker.py $(rankerFlag)

clean:
	rm -f _crawler
	rm -f logs.txt
	@echo "All cleaned."

# For testing MT Crawler from 10 to 100 threads
test_bench:
	@rm -f OUTPUT/crawler_timings.csv
	g++ test_bench.cpp -o _tb -fopenmp
	./_tb
	@rm -f _tb
	python3 test_bench.py
	python3 scripts/speedup_report.py
	@echo "Successfully testing finished."
