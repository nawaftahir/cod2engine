# cod2rad64.exe 1.0 (the 64-bit light compiler of the Call of Duty 2 mod tools), built with the x64 compiler of
# Visual Studio 2005 Beta 2 (cl 14.00.50215, link 8.00.50215) from the same source as cod2rad.exe.
#
#   make toolchain  build the compiler image (on top of ../cod2rad's image)
#   make            build/cod2rad64.exe; the last step runs mt.exe, which needs Windows with WSL
#   make check      build + compare with ANCHOR (your own copy of the retail exe)

IMAGE    := cod2-msvc80b2-x64
OUT      := build/cod2rad64.exe
ANCHOR ?= cod2rad64.exe
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2006-01-13 23:23:21
PDB_GUID  := 1d12d0c5cfc7f547918606cf00191242
PDB_AGE   := 9

include srcs.mk
obj64   = $(subst /,_,$(basename $(1))).obj

ifndef IN_IMAGE

# build/x64 is /w in the container. The linker's choice between equal functions depends on its input down to the paths,
# so the object names and folders stay as they are.
$(OUT) all:
	@python3 ../../tools/stage.py $(CURDIR)
	@mkdir -p build/x64/build/obj build/x64/build/lobj
	@gcc -m32 -shared -fPIC -O2 -o build/x64/build/guidpin.so guidpin.c
	python3 x64/helpers.py build/cod2src build/x64/src x64/helpers.json
	docker run --rm --network none -v $(CURDIR):/r:ro -v $(CURDIR)/build/x64:/w -w /r $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 link64; s=$$?; chown -R $(shell id -u):$(shell id -g) /w; exit $$s'
	@# the manifest: mt.exe has to run on Windows (WSL does that), Wine writes two fields of the resource section differently
	docker run --rm --network none $(IMAGE) cat /opt/vs8/vc/bin/mt.exe > build/x64/mt.exe
	@chmod +x build/x64/mt.exe
	@printf '<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">\r\n</assembly>' > build/x64/a.manifest
	@cp build/x64/build/cod2rad64.exe build/x64/cod2rad64.exe
	cd build/x64 && ./mt.exe -nologo -manifest a.manifest '-outputresource:cod2rad64.exe;#1'
	@cp build/x64/cod2rad64.exe $(OUT)

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) ../../toolchains/msvc80b2-x64

clean:
	rm -rf build

.PHONY: $(OUT) all check toolchain clean

else

BIN64  := /opt/vs8/vc/bin/x86_amd64
TREE64 := /e/projects/cod2src

# drive E: and the source tree live in the container; the debug database's client stub needs an RPC server that Wine cannot run
setup64:
	@mkdir -p /e/projects/cod2/bin
	@cp -r /w/src $(TREE64)
	@ln -sfn /e $$HOME/.wine/dosdevices/e:
	@cp /opt/vs8/common7/ide/mspdbcore.dll $(BIN64)/mspdb80.dll

# __FILE__ in the asserts: own files as .\X.cpp, the rest as ..\<path>
define compile64
/w/build/obj/$(call obj64,$(1)): setup64
	@cd $(TREE64)/cod2rad && wine $(BIN64)/cl.exe /nologo /c /W0 /O2 /MT /Z7 /DCOD2RAD '/FoZ:$$(subst /,\,$$@)' '$(if $(filter cod2rad/%,$(1)),.\$(notdir $(1)),..\$(subst /,\,$(1)))' > $$@.log 2>&1 || (cat $$@.log; false)
endef
$(foreach s,$(SRCS),$(eval $(call compile64,$(s))))

link64: $(foreach s,$(SRCS),/w/build/obj/$(call obj64,$(s)))
	@cp $^ /w/build/lobj/
	@printf '%s\n' '/NOLOGO /MACHINE:X64 /SUBSYSTEM:CONSOLE /FIXED /BASE:0x400000 /LARGEADDRESSAWARE /RELEASE /DEBUG' \
		'/PDB:e:\projects\cod2\bin\cod2rad64.pdb /OPT:REF /OPT:ICF /MAP:build\cod2rad64.map /OUT:build\cod2rad64.exe' \
		'$(foreach s,$(SRCS),build/lobj/$(call obj64,$(s)))' 'winmm.lib kernel32.lib user32.lib gdi32.lib' > /w/build/link.rsp
	@cd /w && export FAKETIME='$(LINK_TIME)' TZ=UTC FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) /w/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN64)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' /w/build/link.log

.PHONY: setup64 link64

endif
