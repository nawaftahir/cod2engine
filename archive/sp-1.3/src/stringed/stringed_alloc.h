// stringed_alloc.h -- string and map types of the localized text.
#pragma once
#include <string>
#include <map>
#include <stdlib.h>
#include <new>

struct LocalizeStringName
{
};

struct mapStringEntriesName_t
{
};

// Memory comes from the C heap, not from the engine allocators.
template<class Type, class Name> class Allocator
{
public:
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;
	typedef Type *pointer;
	typedef const Type *const_pointer;
	typedef Type &reference;
	typedef const Type &const_reference;
	typedef Type value_type;

	template<class Other> struct rebind { typedef Allocator<Other, Name> other; };

	Allocator() {}
	template<class Other> Allocator( const Allocator<Other, Name> & ) {}

	pointer allocate( size_type n ) { return (pointer)malloc( n * sizeof(Type) ); }
	void deallocate( pointer p, size_type n ) { free( p ); }
	void construct( pointer p, const Type &val ) { new( p ) Type( val ); }
	void destroy( pointer p ) { p->~Type(); }
	size_type max_size() const { return (size_type)0x7fffffff; }
	pointer address( reference x ) const { return &x; }
	const_pointer address( const_reference x ) const { return &x; }
	bool operator==( const Allocator & ) const { return true; }
	bool operator!=( const Allocator & ) const { return false; }
};

#ifdef _WIN32
typedef std::basic_string< char, std::char_traits<char>, Allocator<char, LocalizeStringName> > LocalizeString;
#else
typedef std::string LocalizeString;
#endif

typedef std::map< LocalizeString, LocalizeString, std::less<LocalizeString>, Allocator< std::pair<const LocalizeString, LocalizeString>, mapStringEntriesName_t > > mapStringEntries_t;
