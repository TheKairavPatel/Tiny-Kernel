CXX      := g++
CXXFLAGS := -std=c++20 -O3 -march=native -flto -pthread

TARGET := pipeline

SRCS := main.cpp \
        feedserver/feedserver.cpp \
        feedreader/feedreader.cpp \
        dispatcher/dispatcher.cpp \
        aggregator/aggregator_worker.cpp \
        aggregator/aggregator_pool.cpp \
        broadcast/broadcast.cpp

$(TARGET):
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)