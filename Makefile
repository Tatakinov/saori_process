LIBRARY			= process.dll
CXX					= g++
CXXFLAGS		= -I . -Wall -O2 -std=c++17
LD					= g++
LDFLAGS			= -shared -luser32 -lgdi32
OBJS				= saori.o saori_windows.o header.o request.o response.o child_process.o sstp_client.o
ALL					= all

.SUFFIXES: .cc .o

.PHONY: all
all: $(LIBRARY)

$(LIBRARY): $(OBJS)
	$(LD) $(LDFLAGS) -o $(LIBRARY) $(OBJS)

child_process.o: child_process.cc
	cl.exe /std:c++17 /EHsc /Fo:child_process.o -c $<

.cc.o:
	$(CXX) $(CXXFLAGS) -c $<

.PHONY: clean
clean:
	rm -f *.o *.exp *.lib *.exe *.dll
