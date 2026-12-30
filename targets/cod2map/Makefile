# cod2map.exe 1.0 (the map compiler of the Call of Duty 2 mod tools), built with Visual C++ .NET 2003
# (cl 13.10.3077, link 7.10), plain /O2 objects (no /GL) and the static C runtime.
#
#   make toolchain  build the compiler image (same image as ../cod2radiant, see README.md)
#   make D3DX9_LIB=/path/to/d3dx9.lib            build/cod2map.exe
#   make check D3DX9_LIB=... ANCHOR=...          build + compare with ANCHOR (your own copy of the retail exe)

IMAGE  := cod2-radiant-msvc71
OUT    := build/cod2map.exe
ANCHOR ?= cod2map.exe
# Lib/x86/d3dx9.lib of the DirectX SDK of August 2005
D3DX9_LIB ?= d3dx9.lib
D3DX9_SHA := b8e6e388d83849328cd291064b075369233f20153bc6ad575aaab557cd89241b
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2006-03-08 00:44:38
PDB_GUID  := 68c7786d090e3443b9c1584fafa6c251
PDB_AGE   := 28

ifndef IN_IMAGE

$(OUT) all:
	@python3 ../../tools/stage.py $(CURDIR)
	@mkdir -p build
	@echo "$(D3DX9_SHA)  $(D3DX9_LIB)" | sha256sum -c --quiet
	@cp "$(D3DX9_LIB)" build/d3dx9.lib
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 $(OUT); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) ../../toolchains/msvc71

clean:
	rm -rf build

.PHONY: $(OUT) all check toolchain clean

else

include srcs.mk
OBJS := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

OPT    ?= /O2 /Oy- /GS /MT /Z7
BIN    := /opt/msvc710/Vc7/bin
win     = $(subst /,\,$(1))

# __FILE__ in the asserts records the retail paths: every file is compiled from c:\trees\cod2src\cod2map,
# its own files as .\X.cpp, the rest as \trees\cod2src\<path>
TREE := $(HOME)/.wine/drive_c/trees
INC  := '/I\trees\cod2src\cod2map' '/I\trees\cod2src\src\zlib' /Dinline=__inline /DCOD2MAP

# the container is new each time, so the tree is linked to drive C: on every run
C := $(shell mkdir -p $(TREE)/pch $(TREE)/cod2/bin && ln -sfn $(CURDIR)/build/cod2src $(TREE)/cod2src)

$(OBJS): Makefile srcs.mk
$(foreach s,$(SRCS),$(eval build/obj/$(basename $s).obj: build/cod2src/$s))

# header dependencies from /showIncludes (system headers skipped)
deps = awk -v obj=$@ -v dir=build/cod2src/cod2map -f build/deps.awk build/files.lst $@.log > $@.d

-include $(OBJS:=.d)

# /YX (automatic precompiled header) and two runs per file: the second one reads the precompiled header, as the retail
# build did. cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
define compile
@mkdir -p $(dir $@)
@rm -f $@ $@.log
@cd $(TREE)/cod2src/cod2map && for i in 1 2; do wine $(BIN)/cl.exe /nologo /c /showIncludes /W0 $(OPT) $(INC) /YX \
	'/Fpc:\trees\pch\$(subst /,_,$*).pch' '/Fo$(call win,Z:$(CURDIR)/$@)' $(1) >> $(CURDIR)/$@.log 2>&1 || { grep -v including $(CURDIR)/$@.log; exit 1; }; done
@$(deps)
endef

build/obj/cod2map/%.obj:
	$(call compile,'.\$(notdir $(filter cod2map/$*.%,$(SRCS)))')

build/obj/%.obj:
	$(call compile,'\trees\cod2src\$(call win,$(filter $*.%,$(SRCS)))')

LFLAGS := /NOLOGO /SUBSYSTEM:CONSOLE,4.0 /FIXED /BASE:0x400000 /STACK:0x400000 /DEBUG /INCREMENTAL:NO \
	/PDB:c:\trees\cod2\bin\cod2map.pdb /OUT:$(OUT) /MAP:build/cod2map.map

$(OUT): $(OBJS) Makefile
	@rm -f $@
	@printf '%s\n' $(subst \,\\,$(LFLAGS)) $(OBJS) build/d3dx9.lib kernel32.lib user32.lib gdi32.lib > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif
