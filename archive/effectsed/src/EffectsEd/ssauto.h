#pragma once
// SourceSafe automation interfaces (public ssauto.idl order), only up to the slots sourcesafe.cpp calls.
// Slot offsets checked at the call sites: IVSSDatabase 0x1c/0x28/0x30/0x34, IVSSItem 0x1c/0x54-0x70/0x84.

struct IVSSItem;

struct IVSSDatabase : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE Open(BSTR SrcSafeIni, BSTR Username, BSTR Password) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_SrcSafeIni(BSTR *pSrcSafeIni) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_DatabaseName(BSTR *pDatabaseName) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_UserName(BSTR *pUsername) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_CurrentProject(BSTR *pPrj) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_CurrentProject(BSTR Prj) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_VSSItem(BSTR Spec, VARIANT_BOOL Deleted, IVSSItem **ppIVSSItem) = 0;
};

struct IVSSVersions : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE _NewEnum(IUnknown **ppIEnum) = 0;
};

struct IVSSCheckouts : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE get_Item(VARIANT sItem, IDispatch **ppICheckout) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Count(long *piCount) = 0;
	virtual HRESULT STDMETHODCALLTYPE _NewEnum(IUnknown **ppIEnum) = 0;
};

struct IVSSItem : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE get_Spec(BSTR *pSpec) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Binary(VARIANT_BOOL *pbBinary) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_Binary(VARIANT_BOOL bBinary) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Deleted(VARIANT_BOOL *pbDeleted) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_Deleted(VARIANT_BOOL bDeleted) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Type(int *piType) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_LocalSpec(BSTR *pLocal) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_LocalSpec(BSTR Local) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Name(BSTR *pName) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_Name(BSTR Name) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Parent(IVSSItem **ppIParent) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_VersionNumber(long *piVersion) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Items(VARIANT_BOOL IncludeDeleted, IDispatch **ppIItems) = 0;
	virtual HRESULT STDMETHODCALLTYPE Get(BSTR *Local, long iFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE Checkout(BSTR Comment, BSTR Local, long iFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE Checkin(BSTR Comment, BSTR Local, long iFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE UndoCheckout(BSTR Local, long iFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_IsCheckedOut(long *piStatus) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Checkouts(IVSSCheckouts **ppICheckouts) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_IsDifferent(BSTR Local, VARIANT_BOOL *pbDifferent) = 0;
	virtual HRESULT STDMETHODCALLTYPE Add(BSTR Local, BSTR Comment, long iFlags, IVSSItem **ppIItem) = 0;
	virtual HRESULT STDMETHODCALLTYPE NewSubproject(BSTR Name, BSTR Comment, IVSSItem **ppIItem) = 0;
	virtual HRESULT STDMETHODCALLTYPE Share(IVSSItem *pIItem, BSTR Comment, long iFlags) = 0;
	virtual HRESULT STDMETHODCALLTYPE Destroy() = 0;
	virtual HRESULT STDMETHODCALLTYPE Move(IVSSItem *pINewParent) = 0;
	virtual HRESULT STDMETHODCALLTYPE Label(BSTR Label, BSTR Comment) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Versions(long iFlags, IVSSVersions **pIVersions) = 0;
};

struct IVSSVersion : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE get_Username(BSTR *pUsername) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_VersionNumber(long *piVersion) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Action(BSTR *pAction) = 0;
};

struct IVSSCheckout : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE get_Username(BSTR *pUsername) = 0;
};
