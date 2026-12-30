# cod2rad.exe 1.0 (the light compiler of the Call of Duty 2 mod tools), built with Visual C++ .NET 2003
# (cl 13.10.3077, link 7.10), plain /O2 objects (no /GL) and the static C runtime.
#
#   make toolchain  build the compiler image (same image as ../cod2radiant, see README.md)
#   make            build/cod2rad.exe
#   make check      build + compare with ANCHOR (your own copy of the retail exe)
#   make check-all  the same for this exe and cod2rad64.exe (cod2rad64.mk)

IMAGE  := cod2-radiant-msvc71
OUT    := build/cod2rad.exe
ANCHOR ?= cod2rad.exe
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2006-01-14 02:48:04
PDB_GUID  := f22da1ee85e86145afaff509eacbc7a0
PDB_AGE   := 5

ifndef IN_IMAGE

$(OUT) all:
	@mkdir -p build
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 $(OUT); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) ../cod2radiant/toolchain

clean:
	rm -rf build

check-all: check check64

.PHONY: $(OUT) all check check-all toolchain clean

else

include srcs.mk
OBJS := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

OPT    ?= /O2 /Oy- /GS /G7 /MT
BIN    := /opt/msvc710/Vc7/bin
CFLAGS  = /nologo /c /W0 $(OPT)
win     = $(subst /,\,$(1))
out     = '/Fo$(call win,Z:$(CURDIR)/$@)'

# __FILE__ in the asserts records the retail paths: every file is compiled from e:\projects\cod2src\cod2rad,
# its own files as .\X.cpp, the rest as \projects\cod2src\<path>
TREE := build/edrive/projects/cod2src
HEADERS := $(shell find src -name '*.h')

build/tree: Makefile $(HEADERS) $(addprefix src/,$(SRCS))
	@rm -rf build/edrive
	@mkdir -p build/edrive/projects
	@cp -r src $(TREE)
	@mkdir -p $(TREE)/cod2rad/Release
	@touch $@

# the container is new each time, so drive E: is set on every run
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

# cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
build/obj/cod2rad/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE)/cod2rad && wine $(BIN)/cl.exe $(CFLAGS) $(out) .\\$(notdir $(filter cod2rad/$*.%,$(SRCS))) > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

build/obj/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE)/cod2rad && wine $(BIN)/cl.exe $(CFLAGS) $(out) '$(call win,/projects/cod2src/$(filter $*.%,$(SRCS)))' > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

LFLAGS := /NOLOGO /SUBSYSTEM:CONSOLE,4.0 /FIXED /BASE:0x400000 /LARGEADDRESSAWARE /DEBUG \
	/PDB:e:\projects\cod2src\cod2rad\Release\cod2rad.pdb /OPT:REF /OPT:ICF /OUT:$(OUT) /MAP:build/cod2rad.map

$(OUT): $(OBJS) Makefile
	@rm -f $@ $(TREE)/cod2rad/Release/cod2rad.pdb
	@printf '%s\n' $(subst \,\\,$(LFLAGS)) $(OBJS) winmm.lib kernel32.lib user32.lib gdi32.lib > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif

include cod2rad64.mk
