# converter.exe 1.0 (Call of Duty 2 mod tools), built with Visual C++ .NET 2003 (cl 13.10.3077).
#
#   make toolchain  build the compiler image (the one of ../cod2radiant, see README.md)
#   make            build/converter.exe
#   make check      build + compare with ANCHOR (your own copy of the retail exe)

IMAGE  := cod2-radiant-msvc71
OUT    := build/converter.exe
ANCHOR ?= converter.exe
# Perforce client API: 3 libraries and 11 headers in one folder, see README.md
P4API  ?= p4api
P4LIBS := libclient.lib librpc.lib libsupp.lib
P4HDRS := $(addsuffix .h,clientapi clientmerge clientuser error filesys handler keepalive p4tags stdhdrs strbuf strdict)
# LINK.EXE and MSPDB60.DLL of Visual C++ 6 in one folder, see README.md
VC6    ?= vc6
# link time recorded in the retail exe
LINK_TIME := 2006-01-23 22:55:22

ifndef IN_IMAGE

$(OUT) all:
	@mkdir -p build/p4 build/vc6
	@cp -p $(addprefix $(P4API)/,$(P4LIBS) $(P4HDRS)) build/p4/
	@cp -p $(VC6)/LINK.EXE $(VC6)/MSPDB60.DLL build/vc6/
	docker run --rm -v $(CURDIR):/w -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 $(OUT); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) ../cod2radiant/toolchain

clean:
	rm -rf build

.PHONY: $(OUT) all check toolchain clean

else

include srcs.mk
OBJS := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

BIN    := /opt/msvc710/Vc7/bin
win     = $(subst /,\,$(1))
CFLAGS := /nologo /c /MT /O2 /EHsc '/I$(call win,Z:$(CURDIR)/build/p4)'

# __FILE__ in the asserts records the retail path: every file is compiled from e:\trees\asset_manager\asset_manager as .\X.cpp
TREE := build/edrive/trees/asset_manager/asset_manager

build/tree: Makefile $(wildcard src/asset_manager/*)
	@rm -rf build/edrive
	@mkdir -p build/edrive/trees/asset_manager
	@cp -r src/asset_manager $(TREE)
	@touch $@

# the container is new each time, so drive E: is set on every run
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

# cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
build/obj/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE) && wine $(BIN)/cl.exe $(CFLAGS) '/Fo$(call win,Z:$(CURDIR)/$@)' '.\$(filter $*.%,$(SRCS))' > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

# Import library of libmySQL.dll. libmysql.c has the functions the converter calls, the other exports of the dll get an
# empty one: they are never linked, but the import numbers in the exe count them.
build/libmysql.lib: libmysql.def libmysql.c
	@sed -n 's/^    //p' libmysql.def | while read f; do grep -q " $$f(" libmysql.c || echo "void $$f( void ) {}"; done | cat libmysql.c - > build/libmysql.c
	@wine $(BIN)/cl.exe /nologo /c /Fobuild/libmysql.obj build/libmysql.c > build/libmysql.log 2>&1
	@wine build/vc6/LINK.EXE /lib /nologo /def:libmysql.def /machine:ix86 /out:$@ build/libmysql.obj >> build/libmysql.log 2>&1 || (cat build/libmysql.log; false)

LIBS   := winmm.lib build/libmysql.lib $(addprefix build/p4/,$(P4LIBS)) ws2_32.lib kernel32.lib user32.lib advapi32.lib shell32.lib
LFLAGS := /NOLOGO /SUBSYSTEM:CONSOLE /INCREMENTAL:NO /OUT:$(OUT) /MAP:build/converter.map

$(OUT): $(OBJS) build/libmysql.lib Makefile
	@rm -f $@
	@printf '%s\n' $(LFLAGS) $(OBJS) $(LIBS) > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1))"; \
	wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif
