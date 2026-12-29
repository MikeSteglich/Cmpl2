
# Makefile for main control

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


# Commit of the sources, shown behind the version number: 3.0.0 (6ef5ea8), with + if src has been changed since then.
# Empty without git; buildDist.py compiles a copy of the sources and therefore passes the value.
ifeq ($(origin CMPL_BUILD), undefined)
CMPL_BUILD := $(shell git rev-parse --short=7 HEAD 2>/dev/null)
ifneq ($(CMPL_BUILD),)
CMPL_BUILD := $(CMPL_BUILD)$(shell git diff --quiet HEAD -- .. 2>/dev/null || echo +)
endif
endif

# only MainControl.o depends on it
ifneq ($(shell cat .build 2>/dev/null),$(CMPL_BUILD))
$(shell echo $(CMPL_BUILD) > .build)
endif
MainControl.o : .build
MainControl.o : CPPFLAGS += -DCMPL_BUILD='"$(CMPL_BUILD)"'
.build :
	echo $(CMPL_BUILD) > .build

clean:
	-rm *.o
	-rm -f .build

include $(patsubst %.cc,%.d,$(wildcard *.cc))

