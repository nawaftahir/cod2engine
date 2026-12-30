#pragma once

class TextPool
{
public:
	TextPool( int initSize = 10240 );
	~TextPool();

	TextPool *GetNext() { return mNext; }
	void SetNext( TextPool *which ) { mNext = which; }
#ifndef EFFECTSED
	void *operator new( size_t size ) { return Z_MallocInternal(size); }
	void operator delete( void *ptr ) { Z_FreeInternal(ptr); }
#endif

	char *AllocText( char *text, bool addNULL = true, TextPool **poolPtr = 0 );

private:
	char *mPool;
	TextPool *mNext;
	int mSize;
	int mUsed;
};

struct GPObject
{
public:
	GPObject( const char *initName );

	const char *GetName() { return mName; }
	GPObject *GetNext() { return mNext; }
	void SetNext( GPObject *which ) { mNext = which; }
	GPObject *GetInOrderNext() { return mInOrderNext; }
	void SetInOrderNext( GPObject *which ) { mInOrderNext = which; }
	void SetInOrderPrevious( GPObject *which ) { mInOrderPrevious = which; }
#ifndef EFFECTSED
	void *operator new( size_t size ) { return Z_MallocInternal(size); }
	void operator delete( void *ptr ) { Z_FreeInternal(ptr); }
#endif

	bool WriteText( TextPool **textPool, const char *text );

protected:
	const char *mName;
	GPObject *mNext;
	GPObject *mInOrderNext;
	GPObject *mInOrderPrevious;
};

struct GPValue : public GPObject
{
public:
	GPValue( const char *initName, const char *initValue = 0 );
	~GPValue();

	GPValue *GetNext() { return (GPValue *)mNext; }
	GPValue *Duplicate( TextPool **textPool = 0 );
	bool IsList();
	const char *GetTopValue();
	GPObject *GetList() { return mList; }
	void AddValue( const char *newValue, TextPool **textPool = 0 );
	bool Parse( char **dataPtr, TextPool **textPool );
	bool Write( TextPool **textPool, int depth );

private:
	GPObject *mList;
};

struct GPGroup : public GPObject
{
public:
	GPGroup( const char *initName = "Top Level", GPGroup *initParent = 0 );
	~GPGroup();

	GPGroup *GetNext() { return (GPGroup *)mNext; }
	int GetNumSubGroups();
	int GetNumPairs();

	void Clean();
	GPGroup *Duplicate( TextPool **textPool = 0, GPGroup *initParent = 0 );

	void SetWriteable( const bool writeable ) { mWriteable = writeable; }
	GPValue *GetPairs() { return mPairs; }
	GPGroup *GetSubGroups() { return mSubGroups; }

	GPValue *AddPair( const char *name, const char *value, TextPool **textPool = 0 );
	void AddPair( GPValue *newPair );
	GPGroup *AddGroup( const char *name, TextPool **textPool = 0 );
	void AddGroup( GPGroup *newGroup );
	GPGroup *FindSubGroup( const char *name );
	bool Parse( char **dataPtr, TextPool **textPool );
	bool Write( TextPool **textPool, int depth = 0 );

	GPValue *FindPair( const char *key );
	const char *FindPairValue( const char *key, const char *defaultVal = 0 );

private:
	void SortObject( GPObject *object, GPObject **unsortedList, GPObject **sortedList, GPObject **lastObject );

	GPValue *mPairs;
	GPValue *mInOrderPairs;
	GPValue *mCurrentPair;
	GPGroup *mSubGroups;
	GPGroup *mInOrderSubGroups;
	GPGroup *mCurrentSubGroup;
	GPGroup *mParent;
	bool mWriteable;
};

class GenericParser2
{
public:
	GenericParser2();
	~GenericParser2();

	void SetWriteable( const bool writeable ) { mWriteable = writeable; }
	GPGroup *GetBaseParseGroup() { return &mTopLevel; }

	bool Parse( char **dataPtr, bool cleanFirst = true, bool writeable = false );
	void Clean();
	bool Write( TextPool *textPool );

private:
	GPGroup mTopLevel;
	TextPool *mTextPool;
	bool mWriteable;
};
