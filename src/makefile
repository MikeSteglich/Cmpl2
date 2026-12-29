
# Makefile for cmpl

export CXX ?= g++
#export CXXFLAGS ?= -DSTANDALONE -DPROTO -DCHDIR -ggdb -std=c++0x -Wall -Wno-parentheses -lpthread
export CXXFLAGS ?= -DSTANDALONE -DPROTO -DCHDIR  -std=c++0x -Wall -Wno-parentheses -lpthread
# Mögliche Flags:
#				STANDALONE		make standalone cmpl
#               PROTO           protocol file output enabled
#               CHDIR           use of chdir() and getcwd() (if not defined then directories in include are not possible)


CMPLMAKE := makefile

OUTPUT = ../bin/cmpl

# INCLUDES := $(wildcard Control/*.hh)

# Excel files for CmplXlsData (needs CMake, the first build fetches OpenXLSX), without them: make XLSDATA=0
# CMAKEFLAGS: further options for CMake, e.g. the architecture
XLSDATA ?= 1
CMAKEFLAGS ?=
ifeq ($(OS),Windows_NT)
CMAKEGEN := -G "MinGW Makefiles"
# manifest with UTF-8 as code page: file names in models and arguments are UTF-8 as on the other systems (since Windows 10 1903)
WINRES := cmpl.res.o
endif
ifneq ($(XLSDATA),0)
XLSLIB := XlsData/build/libxlsdata.a
export CPPFLAGS += -DCMPL_XLSDATA -DXLSDATA_STATIC
endif

OBJS := $(patsubst %.cc,%.o,$(wildcard *.cc))
LIBS :=

SUBDIRS1 := Control CommonData
SUBDIRS2 := Modules Extensions

%.d: %.cc
	@set -e; rm -f $@; \
	$(CXX) -MM $(CXXFLAGS) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$


$(OUTPUT) : $(OBJS) subobjs $(XLSLIB) $(WINRES)
	$(CXX) -o $(OUTPUT) $(OBJS) $(WINRES) $(SUBDIRS1:%=%/*.o) $(SUBDIRS2:%=%/*/*.o) $(XLSLIB) $(LIBS) -lpthread  

all : $(OUTPUT)

cmpl.res.o : cmpl.rc cmpl.manifest
	windres -i cmpl.rc -o $@

XlsData/build/libxlsdata.a : XlsData/CMakeLists.txt CommonData/JsonValue.cc CommonData/JsonValue.hh $(wildcard XlsData/*.cpp XlsData/*.h)
	@cmake --version >/dev/null || { echo "CMake is missing. Install it or build without Excel files: make XLSDATA=0"; exit 1; }
	cmake $(CMAKEGEN) -S XlsData -B XlsData/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$(firstword $(CXX))" $(CMAKEFLAGS)
	cmake --build XlsData/build --target xlsdata --parallel
	touch $@



.PHONY: subobjs $(SUBDIRS1) $(SUBDIRS2)

subobjs : $(SUBDIRS1) $(SUBDIRS2)

$(SUBDIRS1) $(SUBDIRS2):
	$(MAKE) -C $@


include $(patsubst %.cc,%.d,$(wildcard *.cc))



.PHONY: clean

clean :
	-rm *.o
	-rm -r XlsData/build
	for dir in $(SUBDIRS1) $(SUBDIRS2); do $(MAKE) -C $$dir clean; done


.PHONY: tgz

tgz :
	$(MAKE) -C .. tgz

test :
	$(MAKE) -C ../test test

