# every compiled file in link order (the order retail places them in)
SRCS := \
	src/unknown/before_clipboard.cpp \
	EffectsEd/Clipboard.cpp \
	libs/cmdlib/cmdlib.cpp \
	EffectsEd/com_tools.cpp \
	EffectsEd/ColorBtn.cpp \
	src/qcommon/com_bsp_load_obj.cpp \
	EffectsEd/ComError.cpp \
	EffectsEd/DragCamera.cpp \
	EffectsEd/EffectsEd.cpp \
	EffectsEd/EffectsEdDoc.cpp \
	EffectsEd/EffectsEdFormView.cpp \
	EffectsEd/EffectsEdListView.cpp \
	EffectsEd/EffectsEdRegistry.cpp \
	EffectsEd/EffectsEdView.cpp \
	EffectsEd/EkMFCUtils.cpp \
	EffectsEd/GamePathDlg.cpp \
	EffectsEd/generic_stuff.cpp \
	EffectsEd/GfxFakeImports.cpp \
	EffectsEd/GfxInterface.cpp \
	EffectsEd/GraphEditButton.cpp \
	EffectsEd/MainFrm.cpp \
	EffectsEd/MediaBrowser.cpp \
	EffectsEd/MediaStore.cpp \
	EffectsEd/MiscScene.cpp \
	EffectsEd/NumEdit.cpp \
	EffectsEd/NumRangeEdit.cpp \
	EffectsEd/NumSpinEdit.cpp \
	EffectsEd/OriginDlg.cpp \
	EffectsEd/PathDialog.cpp \
	EffectsEd/PlaybackDlg.cpp \
	EffectsEd/PlaybackToolBar.cpp \
	EffectsEd/PositiveNumEdit.cpp \
	EffectsEd/PropPageCameraShake.cpp \
	EffectsEd/PropPageColor.cpp \
	EffectsEd/PropPageEmitter.cpp \
	EffectsEd/PropPageFxRunner.cpp \
	EffectsEd/PropPageGeneration.cpp \
	EffectsEd/PropPageLine.cpp \
	EffectsEd/PropPageModel.cpp \
	EffectsEd/PropPageMotion.cpp \
	EffectsEd/PropPageMotion2.cpp \
	EffectsEd/PropPagePhysics.cpp \
	EffectsEd/PropPageShader.cpp \
	EffectsEd/PropPageTail.cpp \
	EffectsEd/SegmentPropertyPage.cpp \
	EffectsEd/SegmentPropertySheet.cpp \
	EffectsEd/shader.cpp \
	src/unknown/before_sourcesafe.cpp \
	EffectsEd/sourcesafe.cpp \
	EffectsEd/Spin.cpp \
	EffectsEd/SXButton.cpp \
	EffectsEd/WorldToolBar.cpp \
	src/unknown/before_adler32.c \
	src/zlib/adler32.c \
	src/zlib/compress.c \
	src/zlib/deflate.c \
	src/zlib/infblock.c \
	src/zlib/infcodes.c \
	src/zlib/inffast.c \
	src/zlib/inflate.c \
	src/zlib/inftrees.c \
	src/zlib/infutil.c \
	src/zlib/trees.c \
	src/zlib/uncompr.c \
	src/zlib/unzip.c \
	src/zlib/zutil.c \
	src/cgame/cg_marks.cpp \
	src/xanim/dobj.cpp \
	src/script/scr_memorytree.cpp \
	src/script/scr_stringlist.cpp \
	src/xanim/xmodel.cpp \
	src/xanim/xmodel_load_obj.cpp \
	src/xanim/xmodel_utils.cpp \
	src/universal/assertive.cpp \
	src/universal/com_files.cpp \
	src/universal/com_math.cpp \
	src/universal/com_memory.cpp \
	src/universal/com_shared.cpp \
	src/universal/dvar.cpp \
	src/universal/q_parse.cpp \
	src/universal/q_shared.cpp \
	src/universal/win_threads.cpp \
	src/win32/win_common.cpp

# the effects code is linked as a static library
CORE := \
	src/EffectsCore/EffectPlay.cpp \
	src/EffectsCore/FxMemMgr.cpp \
	src/EffectsCore/CEffectSegment.cpp \
	src/EffectsCore/FxUtil.cpp \
	src/EffectsCore/FxTemplate.cpp \
	src/EffectsCore/FxPrimitives.cpp \
	src/EffectsCore/FxCurve.cpp \
	src/EffectsCore/FxCurve_load_obj.cpp \
	src/EffectsCore/FxScheduler_load_obj.cpp \
	src/EffectsCore/FxSystem.cpp \
	src/EffectsCore/FxUnparse.cpp \
	src/EffectsCore/FxScheduler.cpp \
	src/EffectsCore/FxChannel.cpp \
	src/EffectsCore/GenericParser2.cpp

# per-file flags; everything else: /O2 /GS /GX /DEFFECTSED
build/obj/src/EffectsCore/%.obj: OPT := /O2 /GX /DEFFECTSED
build/obj/src/universal/assertive.obj: OPT := /O2 /GS /EHs /DEFFECTSED
build/obj/src/unknown/before_adler32.obj: OPT := /O2 /Op /GS
build/obj/src/zlib/adler32.obj: OPT := /O2 /GS
build/obj/src/zlib/compress.obj: OPT := /O2 /GS
build/obj/src/zlib/deflate.obj: OPT := /O2 /GS
build/obj/src/zlib/infblock.obj: OPT := /O2 /GS
build/obj/src/zlib/infcodes.obj: OPT := /O2 /GS
build/obj/src/zlib/inffast.obj: OPT := /O2 /GS
build/obj/src/zlib/inflate.obj: OPT := /O2 /GS
build/obj/src/zlib/inftrees.obj: OPT := /O2 /GS
build/obj/src/zlib/infutil.obj: OPT := /O2 /GS
build/obj/src/zlib/trees.obj: OPT := /O2 /GS
build/obj/src/zlib/uncompr.obj: OPT := /O2 /GS
build/obj/src/zlib/unzip.obj: OPT := /O2 /Oy- /Op /GS
build/obj/src/zlib/zutil.obj: OPT := /O2 /Oy- /Op /GS
