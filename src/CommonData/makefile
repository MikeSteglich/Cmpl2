
# Makefile for cmpl common data

CXX ?= g++
CXXFLAGS ?= -DSTANDALONE -DPROTO -DCHDIR -ggdb -std=c++0x -Wall -Wno-parentheses

MODINCL := $(wildcard *.hh)

MODOBJS := $(patsubst %.cc,%.o,$(wildcard *.cc))

%.d: %.cc
	@set -e; rm -f $@; \
	$(CXX) -MM $(CXXFLAGS) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$


cmpl : $(MODOBJS)

all : cmpl

# a header that no longer exists may still be named in old *.d files
%.hh: ;

clean:
	-rm *.o

include $(patsubst %.cc,%.d,$(wildcard *.cc))

