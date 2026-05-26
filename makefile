test : test.cpp
	g++ -o test test.cpp -std=c++11 -lpthread

.PHONY:clean
clean:
	rm -f test