/* date = April 21st 2025 11:58 am */


/////////////////////////////////
// Reflection defined macros for mayorana.h
#define MY_CLASS(...)
#define MY_STRUCT(...)
#define MY_ENUM(...)
#define MY_PROPERTY(...)
///////////////////////////////////

// This framework is written with the prupose of having a centralized API for my personal use and to practice
// the application of the philosophy that less is more and with the simplicity in mind.

// No standard library: only the operating system. These two are the compiler's own headers, with no runtime code behind.
#include <stdarg.h>

#ifndef __cplusplus
#include <stdbool.h>
#endif // !__cplusplus

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef u64 ptr_t; // only 64 bit platforms

typedef signed char s8;
typedef short s16;
typedef int s32;
typedef long long s64;

typedef s32 b32;
typedef void* word_t;


typedef float f32;
typedef double f64;

#define global static
#define global_f static
#define callback_f static
#define forward_f static
#define local static
#define internal_f static

#define ArrayCount(Array) sizeof(Array) / sizeof((Array)[0])
#define OFFSET_OF(c, v) (u32)(ptr_t)&((c*)0)->v


////////////////////////////////////
/////// MEMORY ARENA //////////////

// NOTE: PART MEMORY ARENA


#ifdef __APPLE__
#include <mach/mach.h>
#include <sys/mman.h>
#include <unistd.h>
#define _APPLE
#endif // __APPLE__

#ifdef _WIN32
#define _WINDOWS
#include "Windows.h"
#endif // _WIN32

#ifdef __linux__
#include <sys/mman.h>
#include <unistd.h>
#define _LINUX
#endif // __linux__

#if defined(_APPLE) || defined(_LINUX)
#include <fcntl.h> // open
#endif // _APPLE || _LINUX

/////////////////////////////////
//// PART: CONSOLE, FORMAT, ASSERT
/////////////////////////////////

// No C/C++ standard library in here: only calls to the operating system. <stdarg.h> (va_list) is the compiler's own, with
// no runtime code behind it.

/** Text to stdout. One call is one write: the texts of two threads do not mix. */
global_f void
console_write(char *_text, u32 _length)
{
#ifdef _WINDOWS
	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	if(console && (console != INVALID_HANDLE_VALUE))
	{
		DWORD written = 0;
		WriteFile(console, _text, _length, &written, 0);
	}
#else
	ssize_t written = write(STDOUT_FILENO, _text, _length);
	(void)written;
#endif // _WINDOWS
}

struct text_format_t
{
	char *dest;
	u32 capacity; // without the 0
	u32 length;
};

struct text_format_spec_t
{
	b32 b_left;
	b32 b_zeros;
	u32 width;
	s32 precision; // -1 = not given
	u32 size;      // 0 = int, 1 = l, 2 = ll or z
};

internal_f void
text_format_put_char(text_format_t *_out, char _c)
{
	if(_out->length < _out->capacity)
	{
		_out->dest[_out->length++] = _c;
	}
}

internal_f void
text_format_put_repeated(text_format_t *_out, char _c, u32 _count)
{
	for(u32 idx = 0; idx < _count; ++idx)
	{
		text_format_put_char(_out, _c);
	}
}

/** The text in its width. Zeros go between the sign and the digits. */
internal_f void
text_format_put(text_format_t *_out, text_format_spec_t *_spec, char *_text, u32 _length, b32 _b_number)
{
	u32 padding = (_spec->width > _length) ? (_spec->width - _length) : 0;
	b32 b_zeros = _spec->b_zeros && _b_number && !_spec->b_left;
	u32 at = 0;
	if(!_spec->b_left && !b_zeros)
	{
		text_format_put_repeated(_out, ' ', padding);
	}
	if(b_zeros)
	{
		if((_length > 0) && (_text[0] == '-'))
		{
			text_format_put_char(_out, _text[at++]);
		}
		text_format_put_repeated(_out, '0', padding);
	}
	for(; at < _length; ++at)
	{
		text_format_put_char(_out, _text[at]);
	}
	if(_spec->b_left)
	{
		text_format_put_repeated(_out, ' ', padding);
	}
}

/** Returns the chars written. dest: at least 20 (2^64 in base 10). */
internal_f u32
text_format_u64(char *_dest, u64 _value, u32 _base, b32 _b_upper)
{
	char reversed[20];
	u32 length = 0;
	do
	{
		u32 digit = (u32)(_value % _base);
		char letter = _b_upper ? 'A' : 'a';
		reversed[length++] = (digit < 10) ? (char)('0' + digit) : (char)(letter + (digit - 10));
		_value /= _base;
	} while(_value > 0);
	for(u32 idx = 0; idx < length; ++idx)
	{
		_dest[idx] = reversed[length - 1 - idx];
	}
	return length;
}

#define TEXT_FORMAT_MAX_DECIMALS 9
#define TEXT_FORMAT_F64_MAX_CHARS 352 // sign + the 309 digits of the biggest f64 + point + decimals

/** With exactly this many decimals. dest: TEXT_FORMAT_F64_MAX_CHARS. */
internal_f u32
text_format_f64(char *_dest, f64 _value, u32 _decimals)
{
	u32 length = 0;
	if(_value != _value)
	{
		_dest[0] = 'n';
		_dest[1] = 'a';
		_dest[2] = 'n';
		return 3;
	}
	f64 magnitude = _value;
	if(_value < 0.0)
	{
		_dest[length++] = '-';
		magnitude = -_value;
	}
	if(magnitude > 1.7976931348623157e308)
	{
		_dest[length++] = 'i';
		_dest[length++] = 'n';
		_dest[length++] = 'f';
		return length;
	}

	if(_decimals > TEXT_FORMAT_MAX_DECIMALS)
	{
		_decimals = TEXT_FORMAT_MAX_DECIMALS;
	}
	u64 power = 1;
	for(u32 idx = 0; idx < _decimals; ++idx)
	{
		power *= 10;
	}

	// Past what a u64 holds: its first digits and zeros (a f64 only has about 16 that mean something).
	u32 zeros = 0;
	while(magnitude >= 1e18)
	{
		magnitude /= 10.0;
		++zeros;
	}
	u64 whole = (u64)magnitude;
	u64 fraction = 0;
	if(zeros == 0)
	{
		fraction = (u64)((magnitude - (f64)whole) * (f64)power + 0.5);
		if(fraction >= power) // 0.9996 with 3 _decimals: 1.000
		{
			fraction -= power;
			++whole;
		}
	}

	length += text_format_u64(&_dest[length], whole, 10, false);
	for(u32 idx = 0; idx < zeros; ++idx)
	{
		_dest[length++] = '0';
	}
	if(_decimals > 0)
	{
		_dest[length++] = '.';
		char digits[20];
		u32 digits_length = text_format_u64(digits, fraction, 10, false);
		for(u32 idx = digits_length; idx < _decimals; ++idx)
		{
			_dest[length++] = '0';
		}
		for(u32 idx = 0; idx < digits_length; ++idx)
		{
			_dest[length++] = digits[idx];
		}
	}
	return length;
}

/** printf's format into dest, always 0 terminated and cut if it does not fit. Returns the chars written (without the 0).
 * Knows %s %.*s %ls (ASCII) %c %d %i %u %x %X %f %% with width, '0', '-', precision and the sizes l, ll and z. A spec it
 * does not know is written as it is, with all that follows: its argument cannot be skipped without knowing its size. */
global_f u32
text_format_args(char *_dest, u32 _capacity, char *_format, va_list _args)
{
	if(_capacity == 0)
	{
		return 0;
	}
	// A copy: on Linux a va_list parameter is a pointer in disguise.
	va_list args;
	va_copy(args, _args);
	text_format_t out = { _dest, _capacity - 1, 0 };

	char *at = _format;
	while(*at)
	{
		if(*at != '%')
		{
			text_format_put_char(&out, *at++);
			continue;
		}

		// Flags, width, precision, size.
		char *start = at++;
		text_format_spec_t spec = { false, false, 0, -1, 0 };
		while((*at == '-') || (*at == '0'))
		{
			if(*at == '-')
			{
				spec.b_left = true;
			}
			else
			{
				spec.b_zeros = true;
			}
			++at;
		}
		while((*at >= '0') && (*at <= '9'))
		{
			spec.width = spec.width * 10 + (u32)(*at++ - '0');
		}
		if(*at == '.')
		{
			++at;
			spec.precision = 0;
			if(*at == '*')
			{
				spec.precision = va_arg(args, int);
				++at;
			}
			while((*at >= '0') && (*at <= '9'))
			{
				spec.precision = spec.precision * 10 + (*at++ - '0');
			}
		}
		if(*at == 'z')
		{
			spec.size = 2;
			++at;
		}
		while(*at == 'l')
		{
			++spec.size;
			++at;
		}

		char type = *at;
		if(type)
		{
			++at;
		}

		char number[TEXT_FORMAT_F64_MAX_CHARS];
		u32 length = 0;
		if(type == '%')
		{
			text_format_put_char(&out, '%');
		}
		else if(type == 'c')
		{
			number[0] = (char)va_arg(args, int);
			text_format_put(&out, &spec, number, 1, false);
		}
		else if((type == 's') && (spec.size == 0))
		{
			char *text = va_arg(args, char*);
			if(!text)
			{
				text = (char*)"(null)";
			}
			// Up to the precision without looking for the 0: %.*s texts may not have one.
			while(((spec.precision < 0) || (length < (u32)spec.precision)) && text[length])
			{
				++length;
			}
			text_format_put(&out, &spec, text, length, false);
		}
		else if((type == 's') && (spec.size == 1))
		{
			wchar_t *text = va_arg(args, wchar_t*);
			while(text && *text)
			{
				text_format_put_char(&out, ((u32)*text < 128) ? (char)*text : '?');
				++text;
			}
		}
		else if((type == 'd') || (type == 'i'))
		{
			s64 value = 0;
			if(spec.size >= 2)
			{
				value = va_arg(args, long long);
			}
			else if(spec.size == 1)
			{
				value = va_arg(args, long);
			}
			else
			{
				value = va_arg(args, int);
			}
			u64 magnitude = (u64)value;
			if(value < 0)
			{
				number[length++] = '-';
				magnitude = 0 - magnitude; // right for the smallest s64 too, which has no positive
			}
			length += text_format_u64(&number[length], magnitude, 10, false);
			text_format_put(&out, &spec, number, length, true);
		}
		else if((type == 'u') || (type == 'x') || (type == 'X'))
		{
			u64 value = 0;
			if(spec.size >= 2)
			{
				value = va_arg(args, unsigned long long);
			}
			else if(spec.size == 1)
			{
				value = va_arg(args, unsigned long);
			}
			else
			{
				value = va_arg(args, unsigned int);
			}
			length = text_format_u64(number, value, (type == 'u') ? 10 : 16, type == 'X');
			text_format_put(&out, &spec, number, length, true);
		}
		else if((type == 'f') && (spec.size == 0))
		{
			length = text_format_f64(number, va_arg(args, double), (spec.precision < 0) ? 6 : (u32)spec.precision);
			text_format_put(&out, &spec, number, length, true);
		}
		else
		{
			while(*start)
			{
				text_format_put_char(&out, *start++);
			}
			break;
		}
	}
	va_end(args);
	_dest[out.length] = 0;
	return out.length;
}

global_f u32
text_format(char *_dest, u32 _capacity, char *_format, ...)
{
	va_list args;
	va_start(args, _format);
	u32 length = text_format_args(_dest, _capacity, _format, args);
	va_end(args);
	return length;
}

#define CONSOLE_PRINT_MAX 2048 // chars of one console_print, longer ones are cut

/** printf: text_format's format to stdout. */
global_f void
console_print(char *_format, ...)
{
	char text[CONSOLE_PRINT_MAX];
	va_list args;
	va_start(args, _format);
	u32 length = text_format_args(text, sizeof(text), _format, args);
	va_end(args);
	console_write(text, length);
}

/** Says what failed and stops there: in the debugger if there is one, otherwise the program ends. */
internal_f void
assert_failed(char *_condition, char *_file, u32 _line)
{
	console_print((char*)"%s(%u): assert failed: %s\n", _file, _line, _condition);
#ifdef _MSC_VER
	__debugbreak();
#else
	__builtin_trap();
#endif // _MSC_VER
}

#define MAYORANA_ASSERT(condition)                                                  \
	do                                                                              \
	{                                                                               \
		if(!(condition))                                                            \
		{                                                                           \
			assert_failed((char*)#condition, (char*)__FILE__, (u32)__LINE__);       \
		}                                                                           \
	} while(0)


#define Byte(v) v
#define Kilobyte(v) 1024 * Byte(v)
#define Megabyte(v) 1024 * Kilobyte(v)
#define Gigabyte(v) 1024 * Megabyte(v)

typedef struct arena_t
{
	
	u8* data;
    u64 used;
    u64 size;
    u32 temp_count;
	
} arena_t;

typedef struct memory_t 
{
    arena_t transient;
    arena_t permanent;
	arena_t threads;
    
} memory_t;

global memory_t g_memory;

#ifndef MAYORANA_MEMORY_TRANSIENT_SIZE
#define MAYORANA_MEMORY_TRANSIENT_SIZE Megabyte(100)
#endif // MAYORANA_MEMORY_TRANSIENT_SIZE

#ifndef MAYORANA_MEMORY_THREAD_ARENA_SIZE
#define MAYORANA_MEMORY_THREAD_ARENA_SIZE Megabyte(500)
#endif //MAYORANA_MEMORY_THREAD_ARENA_SIZE

#ifndef MAYORANA_MEMORY_PERMANENT_SIZE
#define MAYORANA_MEMORY_PERMANENT_SIZE Gigabyte(1)
#endif // MAYORANA_MEMORY_PERMANENT_SIZE


///// LOGGING //////

#ifdef MAYORANA_DISABLE_LOGS
#define MAYORANA_LOG(format, ...)
#else 
#define MAYORANA_LOG(format, ...) console_print((char*)"Mayorana Log:" format "\n", ##__VA_ARGS__)
#endif // MAYORANA_DISABLE_LOGS

//////

////// Forward declarations of Init function definitions
internal_f void mayorana_memory_init();


////// Entroy point for the Framework. Must call when initializing the application.
global void
mayorana_init()
{	
	MAYORANA_LOG("---- Framework Init----");
	mayorana_memory_init();
}

internal_f void
mayorana_memory_init()
{
	
	MAYORANA_LOG("--- MEMORY ---");
#ifdef _APPLE
	g_memory.transient.data = (u8*)mmap(0, MAYORANA_MEMORY_TRANSIENT_SIZE, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
	g_memory.permanent.data = (u8*)mmap(0, MAYORANA_MEMORY_PERMANENT_SIZE, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
	g_memory.threads.data   = (u8*)mmap(0, MAYORANA_MEMORY_THREAD_ARENA_SIZE, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);

	MAYORANA_LOG("-- Memory Init MacOS --");
#endif // _APPLE
	
#ifdef _WINDOWS
	g_memory.transient.data = (u8*)VirtualAlloc(0, MAYORANA_MEMORY_TRANSIENT_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	g_memory.permanent.data = (u8*)VirtualAlloc(0, MAYORANA_MEMORY_PERMANENT_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	g_memory.threads.data = (u8*)VirtualAlloc(0, MAYORANA_MEMORY_THREAD_ARENA_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

	MAYORANA_LOG("-- Memory Init Windows --");
#endif // _WINDOWS

#ifdef _LINUX
	g_memory.transient.data = (u8*)mmap(0, MAYORANA_MEMORY_TRANSIENT_SIZE, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	g_memory.permanent.data = (u8*)mmap(0, MAYORANA_MEMORY_PERMANENT_SIZE, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	g_memory.threads.data   = (u8*)mmap(0, MAYORANA_MEMORY_THREAD_ARENA_SIZE, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);

	MAYORANA_LOG("-- Memory Init Linux --");
#endif // _LINUX
	
	
	g_memory.transient.size = MAYORANA_MEMORY_TRANSIENT_SIZE;
    g_memory.permanent.size = MAYORANA_MEMORY_PERMANENT_SIZE;
    g_memory.threads.size = MAYORANA_MEMORY_THREAD_ARENA_SIZE;
	
	MAYORANA_LOG("\n Memory: \n Arena transient: %llu \n Arena permanent: %llu \n Arena Multi-Thread: %llu \n  ----  ---- \n", g_memory.transient.size, g_memory.permanent.size, g_memory.threads.size);	
}


global void
mayorana_shutdown()
{
#if defined(_WINDOWS)
	if(g_memory.permanent.data)
	{
		VirtualFree(g_memory.permanent.data, 0, MEM_RELEASE);
	}
	
	if(g_memory.transient.data)
	{
		VirtualFree(g_memory.transient.data, 0, MEM_RELEASE);
	}
    
#elif defined(_APPLE) || defined(_LINUX)

	if (munmap(g_memory.permanent.data, g_memory.permanent.size) != 0)
	{
		MAYORANA_LOG("Error: munmap failed for permanent memory");
	}

	if (munmap(g_memory.transient.data, g_memory.transient.size) != 0)
	{
		MAYORANA_LOG("Error: munmap failed for transient memory");
	}

	if (munmap(g_memory.threads.data, g_memory.threads.size) != 0)
	{
		MAYORANA_LOG("Error: munmap failed for threads memory");
	}

#else
#pragma error "Platform not implemented for Mayorana Shutdown"
#endif // PLATFORMS IMPLEMENTATION
}



struct scratch_t;

#ifdef __cplusplus
extern "C" {
#endif
	internal_f void _scratch_end(struct scratch_t *scratch);	
#ifdef __cplusplus
}
#endif

/** Definition of a Temp Arena.
 *  Can be used for scope pruposes or maybe out of the current scope.
 *  (juanes.rayo): just using the same name 4ed uses, for simplicity when using it along the code. 
 */
typedef struct scratch_t 
{	
	/** Parent Memory Arena */
    arena_t* arena;
	
	/** Cached memory ptr from the parent arena when created this scratch, when ended, the parent arena is reset to this. */
    u64 cached_parent_used;
    
#ifdef __cplusplus
	
	// C++ constructor/destructor
	
    scratch_t() 
	{
        arena = &g_memory.transient;
        cached_parent_used = arena->used;
        arena->temp_count++;
    }
	
    ~scratch_t() 
	{
		_scratch_end(this);        
    }
#endif
	
} scratch_t;


#ifdef __cplusplus
extern "C" {
#endif //__cplusplus
	
	internal_f void
		scratch_begin(scratch_t *_scratch, arena_t *_arena)
	{
		_scratch->arena = _arena;
		_scratch->cached_parent_used = _scratch->arena->used;
		_scratch->arena->temp_count++;	
	}
	
	internal_f void
		scratch_end(scratch_t *scratch)
	{		
		_scratch_end(scratch);		
	}
	
	internal_f void
		_scratch_end(scratch_t *scratch)
	{
		if(scratch->arena)
		{
			scratch->arena->used = scratch->cached_parent_used;
			scratch->arena->temp_count--;			
			
			scratch->arena = 0;
			scratch->cached_parent_used = 0;
		}				
	}
	
	
	
#ifdef __cplusplus
}
#endif // __cplusplus


word_t 
_push_size(arena_t *_arena, u64 _size)
{
    if(_arena->used + _size > _arena->size)
    {
        console_print((char*)"Arena with size %llu trying to allocate %llu. Not enough space. \n", _arena->size, _size);

        MAYORANA_ASSERT(false);
    }
    
    u8* data = _arena->data + _arena->used;
    _arena->used += _size;

    return data;
}

// An arena is reused (scratch, reset_arena), so what it gives back holds whatever was there before: this one clears it.
word_t
_push_size_zeroed(arena_t *_arena, u64 _size)
{
    u8 *data = (u8*)_push_size(_arena, _size);
    for(u64 idx = 0;
        idx < _size;
        ++idx)
    {
        data[idx] = 0;
    }

    return data;
}


global_f arena_t 
push_arena(arena_t *arena, u32 requested)
{
	arena_t result;
	result.data = 0;
	result.used = 0;
	result.size = 0;
	result.temp_count = 0;
	
	if(arena->used + requested < arena->size)
	{
		result.data = arena->data + (arena->size - requested);
		result.used = 0;
		result.size = requested;
		
		arena->size = arena->size - requested;		
		
		MAYORANA_LOG("Pushing arena: Old Arena now is -> Size: %llu, New Arena -> Size: %llu", arena->size, result.size);
	}	
	
	return result;
}

global_f void 
reset_arena(arena_t *arena)
{
	arena->used = 0;
}

#define push_struct(arena, type) (type*)_push_size(arena, sizeof(type))
#define push_array(arena, count, type) (type*)_push_size(arena, (count) * sizeof(type))
#define push_size(arena, size) _push_size(arena, size)
#define push_struct_zeroed(arena, type) (type*)_push_size_zeroed(arena, sizeof(type))
#define push_array_zeroed(arena, count, type) (type*)_push_size_zeroed(arena, (count) * sizeof(type))
#define push_size_zeroed(arena, size) _push_size_zeroed(arena, size)

#ifdef __cplusplus

#define CONTROLLED_SCRATCH(arena) \
scratch_t scratch;       \
scratch_begin(&scratch, arena);    \
arena_t* temp_arena = scratch.arena; \

#endif // __cplusplus


#define SCRATCH() \
scratch_t scratch;       \
scratch_begin(&scratch, &g_memory.transient);    \
arena_t* temp_arena = scratch.arena; \

#define SCRATCH_ARENA(a) \
scratch_t scratch;       \
scratch_begin(&scratch, a);    \
arena_t* temp_arena = scratch.arena; \


#define S_SCRATCH(memory) \
scratch_t scratch;       \
scratch_begin(&scratch, &memory->transient);    \
arena_t* temp_arena = scratch.arena; \

// Creating memory space for the threads memory that is going to be used.
#define THREADING_SCRATCH() \
scratch_t t_scratch;       \
scratch_begin(&t_scratch, &g_memory.threads);    \
arena_t* threads_arena = t_scratch.arena; \

#define SCRATCH_END() scratch_end(&scratch);
#define THREADING_SCRATCH_END() scratch_end(&t_scratch);




//////////////////////////////
/////// BUFFER //////////////

//NOTE: PART BUFFER


void 
bytes_copy(void *d, void* s, u32 size)
{
	u8 *source = (u8*)s;
	u8 *destination = (u8*)d;
	for(u32 idx = 0; idx < size; ++idx, source++, destination++)
	{
		*destination = *source;
	}
}

bool
bytes_compare(void *r, void *l, u32 size)
{
	u8* r_bytes = (u8*)(r);
	u8* l_bytes = (u8*)(l);
	
	for(u32 idx = 0; idx < size; ++idx)
	{
		u8 value_r = r_bytes[idx];
		u8 value_l = l_bytes[idx];
		
		if(value_r != value_l)
		{
			return false;
		}
	}
	
	return true;
}

void
bytes_set(void *mem, u32 val, u32 size)
{
	u8 *bytes = (u8*)mem;
	for(u32 idx = 0; idx < size; ++idx, bytes++)
	{
		*bytes = val;
	}
}


///// BUFFER FORWARD DECLARATIONS

struct buffer_t;
global bool buffer_is_equal(struct buffer_t a, struct buffer_t b);
global_f void buffer_copy_deep(const struct buffer_t *_src, struct buffer_t *_dest);

/////

/**
 *  This acts as a memory container of data.
 *  It is very important to note that if we use a buffer and write to it, when creating a buffer from that memory, 
 *  the memory will NOT be 0, as we would have garbage from the previus use. 
 *
 *  Normally a buffer is used when writing some bytes to it, so we would know beforehand how many bytes we would need.
 *  But if we would use this for an array or a string, we would need to set the mem to 0 when using.
 **/


MY_STRUCT(CustomPrinter)
struct buffer_t
{
	MY_PROPERTY()
		u8* data;
	
	MY_PROPERTY()
    u64 size;
	
#ifdef __cplusplus
    inline bool operator==(const buffer_t& other) const 
	{
        return buffer_is_equal(*this, other);
    }
	
    inline bool operator!=(const buffer_t& other) const 
	{
        return !(*this == other);
    }	
#endif // __cplusplus
	
};


#define BUFFER_DATA(buffer, type, at) ((type*)buffer.data)[at]
#define BUFFER(buffer, type) (type*)buffer.data


global bool 
is_in_bounds(buffer_t _buffer, u64 _at)
{
	b32 result = (_at < _buffer.size);
	return result;
}

global_f void
buffer_copy_deep(const buffer_t *_src, buffer_t *_dest)
{
	MAYORANA_ASSERT(_src->size <= _dest->size);
	bytes_copy(_dest->data, _src->data, (u32)_src->size);
}

global buffer_t
create_buffer(arena_t *_arena, u64 _size)
{
	buffer_t result = {0, 0};
	if(!_size)
	{
		return result;
	}	
	
	void* allocated_data  = push_size(_arena, _size);
	if(allocated_data == 0)
	{
		return result;
	}
	
	result.data = (u8*)allocated_data;
	result.size = _size;
	
	return result;
}

global bool 
buffer_is_equal(buffer_t a, buffer_t b)
{
	if(a.size != b.size)
	{
		return false;
	}
	
	u8 *a_data = (u8*)a.data;	
	u8 *b_data = (u8*)b.data;
	for(u64 i = 0; i < a.size; ++i)
	{
		if(a_data[i] != b_data[i])
		{
			return false;
		}	
	}
	
	return true;
}


// With the memory arena we only need to set the buffer to 0.
global void 
free_buffer(buffer_t *_buffer)
{
	if(_buffer->data)
	{		
		_buffer->data = 0;
	}	
}




//////////////////////////////////
/////// STRING //////////////////

// NOTE: PART STRING

/////// Forward Declarations ///////
struct string_t;

global void
string_push_char(struct string_t *_str, u8 character);

global bool 
string_contains(struct string_t *_str, const char* b);

global bool 
is_equal_cstr(const struct string_t *_str, const char* b);

global_f void
print_string( struct string_t *string);
//////



global_f u32 
cstr_size(const char* _str)
{	
	// LOOOOOVE THIS EASY AND SIMPLE AND BEAUTIFUL WONDERFUL CODE
	if(_str == 0)
	{
		return 0;
	}
	
	u8* at = (u8*)_str;
	u8* start = at;
    
	for(;*at; ++at);
	
	return at - start;
}

global_f bool 
cstr_compare(char *a, char *b)
{
	u32 a_size = cstr_size(a);
	u32 b_size = cstr_size(b);
	
	if(a_size != b_size)
	{
		return false;
	}
	
	return bytes_compare(a, b, a_size);
}


/// FORWARD DECLARATIONS ///
//global_f string_t string_copy_deep(arena_t *_arena, const string_t *_other);


MY_STRUCT(CustomPrinter)
struct string_t
{
	MY_PROPERTY()
		buffer_t buffer;
	
	MY_PROPERTY()
    u32 size;
	
#ifdef __cplusplus	
	
	
	string_t() = default;	  
    
	string_t(string_t const& _other)
	{
		this->buffer = _other.buffer;
		this->size = _other.size;
	}
	
	string_t(string_t&& r_value)
	{
		this->buffer = r_value.buffer;
		this->size = r_value.size;
		
		// TODO function to reset buffer.
		r_value.buffer.data = 0;
		r_value.buffer.size = 0;
		
		r_value.size = 0;
	}
	
	// Use the copy constructor or the RValue move constructor in stead.ks
	inline string_t operator=(string_t const& _other)
	{		
		this->buffer = _other.buffer;
		this->size = _other.size;
		
		return *this;
	}; 
	
	inline string_t operator= (string_t&& r_value)
	{
		this->buffer = r_value.buffer;
		this->size = r_value.size;
		r_value.buffer.data = 0;
		r_value.buffer.size = 0;
		r_value.size = 0;
		
		return *this;
	}		
	
    // Compare with C string
    inline bool operator==(const char* other) const 
	{
        return is_equal_cstr(this, other);
    }
	
    // Compare with another string_t
    inline bool operator==(const string_t& other) const 
	{
		// TODO This is not exactly right, since 
		// we can have strings with buffers with different sizes and the content is the same
		// make this content sensitive.
        return buffer == other.buffer;
    }
	
	inline bool operator!=(const string_t& other) const 
	{
		
		return !operator==(other);
    }
	
    // Char access
    inline u8& operator[](u32 index) 
	{
        MAYORANA_ASSERT(index < size);
		u8 *buffer_as_data = (u8*)buffer.data;
        return buffer_as_data[index];
    }
	
    inline const u8& operator[](u32 index) const 
	{
        MAYORANA_ASSERT(index < size);
		u8 *buffer_as_data = (u8*)buffer.data;
        return buffer_as_data[index];
    }
	
    // Append character (like push_char)
    inline void operator += (char c) 
	{
        string_push_char(this, c);
    }
	
	
	char* to_cstr() const
	{
		return (char*)buffer.data;
	}
	
    // Optional: Convert to const char*
    inline const char* operator *() const 
	{
		return to_cstr();
    }
	
	bool contains(const char* b)
	{
		return string_contains(this, b);
	}
	
	bool is_empty()
	{
		return size == 0;
	}
	
	void print()
	{
		print_string(this);
	}
	
    
#endif // __cplusplus
	
};


#define DEFAULT_EMPTY_STRING_LEN 20


/* Creates a string.
* 1. _content is not empty, so string size will mach _contentsize.
* 2. _content is not empty neither _size, then internal buffer will be _content size + _size + 1.
* 3. _content is empty but string not _size, then internal buffer will be _size + 1.
* 4. _content and _size are empty, then DEFAULT_EMPTY_STRING_LEN + 1 will be internal buffer size;
*/

// string raw default size
#define STRING(arena) make_string(arena, DEFAULT_EMPTY_STRING_LEN, 0)
// string sizeght 
#define STRING_L(arena, size) make_string(arena, size, 0)
// string verbal
#define STRING_V(arena, content) make_string(arena, 0, content)

#define STRING_C(arena, format, ...) make_string_from_c_char(arena, format, ##__VA_ARGS__)

// TODO: Figuring out a way of handling VL strings after creation.
// string verbal size, ready to be expanded
#define STRING_VL(arena, size, content) make_string(arena, size, content)

// string content macro
#define STRING_CONTENT(s) (char*)s.buffer.data

global string_t
make_string(arena_t *_arena, u32 _size, const char* _content)
{
	string_t result;
	u32 content_size = cstr_size(_content);
	
	u32 string_buffer_size = 0;
	if(content_size > 0)
	{				
		string_buffer_size = (_size > 0) ? (content_size + _size) : (content_size);	
	}
	else
	{
		if(_size == 0)
		{
			_size = DEFAULT_EMPTY_STRING_LEN;
		}
		
		string_buffer_size = _size;
	}
	
	// null operator;
	string_buffer_size += 1;
	
	buffer_t buffer_str = create_buffer(_arena, string_buffer_size);
	u8 *data_as_u8 = (u8*)buffer_str.data;
	
	// Reset the memory to 0 since we are using arena allocator, we can run into garbage from previous written bytes.
	bytes_set(data_as_u8, 0, string_buffer_size);
	data_as_u8[string_buffer_size - 1] = '\0';
	
	
	result.buffer = buffer_str;
	result.size = 0;
	
	if(content_size > 0)
	{
		MAYORANA_ASSERT(content_size + 1 <= buffer_str.size);
		for(u32 i = 0; i < content_size; ++i)
		{
			u8 *buffer_as_data = (u8*)buffer_str.data;
			buffer_as_data[i] = _content[i];
		}
		
		result.size = content_size;
	}	
	
	return result;
}

#define STRING_FORMAT_MAX 1024 // chars of a STRING_C, longer ones are cut

global string_t
make_string_from_c_char(arena_t *_arena, const char* _format, ...)
{
	char text[STRING_FORMAT_MAX];
	va_list args;
	va_start(args, _format);
	text_format_args(text, sizeof(text), (char*)_format, args);
	va_end(args);
	return STRING_V(_arena, text);
}

global void
string_push_char(string_t *_str, u8 character)
{
	if(_str == 0)
	{
		return;
	}
	
	// if hit, then request more memory for this string buffer upon creation.
	MAYORANA_ASSERT((_str->size + 1) < (_str->buffer.size));
	
	u8 *buffer_as_data = (u8*)_str->buffer.data;
	
    buffer_as_data[_str->size++] = character;
    buffer_as_data[_str->size] = '\0';		
}

global_f string_t
string_copy_deep(arena_t *_arena, const string_t *_other)
{
	string_t result;
	buffer_t this_new_buffer;
	
	u8* new_data = (u8*)_push_size(_arena, _other->buffer.size);
	this_new_buffer.data = new_data;
	this_new_buffer.size = _other->buffer.size;
	
	buffer_copy_deep(&_other->buffer, &this_new_buffer);
	
	result.buffer = this_new_buffer;
	result.size = _other->size;
	
	return result;	
}

// TODO TEST
global bool 
is_equal_cstr(const struct string_t *_str, const char* b)
{
	u32 c_str_size = cstr_size(b);	
	if(c_str_size != _str->size)
	{
		return false;
	}
	
	u8 *buffer_as_data = (u8*)_str->buffer.data;		
	for(u32 i = 0; i < c_str_size; ++i)
	{
		// Both as bytes: a char can have a sign, and then a letter with an accent would not be equal to itself.
		if(buffer_as_data[i] != (u8)b[i])
		{
			return false;
		}
	}
	
	return true;
}

global bool 
string_contains(string_t *_str, const char* b)
{	
	u32 c_str_size = cstr_size(b);
	if((_str == 0) || (c_str_size == 0) || (_str->size < c_str_size))
	{
		return false;
	}
	
	// Every place where b still fits.
	u8 *buffer_as_data = (u8*)_str->buffer.data;
	for(u32 i = 0; i + c_str_size <= _str->size; ++i)
	{
		if(bytes_compare(buffer_as_data + i, (void*)b, c_str_size))
		{
			return true;
		}
	}
	
	return false;
}

global_f void print_string(struct string_t *string)
{
	u8 *buffer_as_data = (u8*)string->buffer.data;
	console_print((char*)"%s \n", buffer_as_data);
}




/////////////////////////////////////////////
/////////// DATA STRUCTURES ////////////////

// NOTE: PART DATA STRUCTURES

///// LINKED LIST IMPLEMENTATION /////
// NOTE: PART LIST

// TODO Make iterator for the list for C++
typedef struct list_node_t
{
	void *data;
	u32 index;
	struct list_node_t *next_sibling;
	
} list_node_t;

typedef struct
{		
	list_node_t *head;
	u32 size;
} list_t;


internal_f list_node_t*
list_add_element(arena_t *_arena, list_t *_list, void* _data, u32 _size);

internal_f list_t 
make_list(arena_t *_arena, void* _data);


#define LIST_ADD(arena, list, data, type) list_add_element(arena, &list, &data, sizeof(type))
#define LIST(arena) make_list(arena, 0)
#define LIST_NODE_DATA(list_node, type) (type*)list_node->data

// TODO: create the C++ iterator overload.
#define LIST_FOREACH(type, variable, list) \
for(list_node_t *it = list.head; it != 0 && (variable = LIST_NODE_DATA(it, type)); it = it->next_sibling)
/*
 * Usage:
LIST_FOREACH(struct_t, struct_varialbe, struct_list)
{
   do stuff with "struct_variable".
}
*/

#define PRINT_LIST(type, list, format, ...) \
type* value = 0;\
LIST_FOREACH(type, value, list) \
{ \
if(it->next_sibling == 0)\
{\
console_print((char*)format "\n", ##__VA_ARGS__);\
}\
else\
{\
console_print((char*)format", ", ##__VA_ARGS__);   \
}\
}\

internal_f list_t 
make_list(arena_t *_arena, void* _data)
{
	list_t result;	
	result.size = 0;	
	result.head = 0;
	
	if(_data)
	{
		list_node_t *node = push_struct(_arena, list_node_t);
		
		if(node)
		{
			result.head = node;
			result.size++;
		}
	}
	
	return result;
}


internal_f list_node_t*
list_add_element(arena_t *_arena, list_t *_list, void* _data, u32 _size)
{
	if(_data == 0)
	{
		return 0;
	}
	
	if(_list)
	{
		list_node_t *node = push_struct(_arena, list_node_t);
		void *node_data = push_size(_arena, _size);
		node->data = node_data;
		node->next_sibling = 0;
		node->index = _list->size;
		
		if(node_data == 0)
		{
			return 0;
		}
				
		bytes_copy(node_data, _data, _size);
		
		if(node)
		{
			if(!_list->head)
			{
				_list->head = node;
			}
			else
			{
				list_node_t *prev_head = _list->head;
				node->next_sibling = prev_head;
				_list->head = node;
			}
			
			_list->size++;
		}
		
		return node;
	}
	
	return 0;
	
}

/*global list_node_t* list_get_tail(list_t *_list)
{

}*/

////////////////////
/// LIST SORTING ///

// NOTE: PART LIST SORTING

////////////////////
//// MERGE SORT ////
/* Compare function definition. Possible outcomes:
*  |-1 a < b|
*  |0 a == b|
*  |1 a > b |
*/
typedef s8 (*list_compare_fn)(const void*, const void*);

global void
merge_sort(list_node_t **_head_ref, list_compare_fn compare);

internal_f void
split_list(list_node_t *_source, list_node_t **_front_ref, list_node_t **_back_ref)
{
	list_node_t *slow = _source;
	list_node_t *fast = _source->next_sibling;
	
	// Splitting the list in 2, fast advances by 2 nodes and slow by 1, so when fast finishes the list, then slow is at the middle.
	while(fast)
	{
		fast = fast->next_sibling;
		if(fast)
		{
			slow = slow->next_sibling;
			fast = fast->next_sibling;
		}
	}
	
	*_front_ref = _source;
	*_back_ref = slow->next_sibling;
	slow->next_sibling = 0;	
}

internal_f list_node_t*
merge_sorted_lists(list_node_t *a, list_node_t *b, list_compare_fn compare)
{
	// Keep comparing the both lists separately and adding nodes as they are less than the other.
	/*
     *  a = 2, 5, 7; b = 3, 6, 8;
     *  2-3 -> add 2 => 5 - 3 -> add 3 == > 5 - 6 -> add 5 ==> 7 - 6 -> add 6 ==> 7 - 8 -> add 7 ==> 8 since a is empty. return list.
    */
	if(!a) return b;
	if(!b) return a;
	
	list_node_t *result = 0;
	
	if(compare(a->data, b->data) <= 0)
	{
		result = a;
		result->next_sibling = merge_sorted_lists(a->next_sibling, b, compare);
	}
	else
	{
		result = b;
		result->next_sibling = merge_sorted_lists(a, b->next_sibling, compare);
	}
	
	return result;
}


global_f void
merge_sort(list_node_t **_head_ref, list_compare_fn compare)
{
	list_node_t *head = *_head_ref;
	if(!head || head->next_sibling == 0)
	{
		return;
	}
	
	list_node_t *a, *b;
	split_list(head, &a, &b);
	
	merge_sort(&a, compare);
	merge_sort(&b, compare);
	
	*_head_ref = merge_sorted_lists(a, b, compare);	
}

//NOTE: PARTEND LIST


///////////////////////////////
/////// HASH MAP //////////////
/*
 For this implementation of the Hash Table, we are going to use Linear Implementation of buckets, with probing linearly when having a collision,
 and having a state flag for the buckets.

 The buckets will be a linear array with a fixed size, that means this is a Fix Sized Hash-Map as I use memory arenas as our main memory allocator.

To probe( iterate with an algorithmg and compare keys to the target one ).

Probing - Linear for now
- Add:
    - empty - then add there and mark as used.
    - stale - old used bucket, keep probing to make sure the key is not already present, remember this bucket, so we keep probing until found either an emptyslot or we reach the end of the bucket array.
    - used - just keep probing.
    
- Find:
    - Same logic as above.

- Remove:
    - Same logic as above, but in this case we mark the backet as stale and set the ptr to 0, so we dont point to old data in memory.

Probing- 
 Stop Condition - when probbed capacity buckets.


-> BUCKETS:
   - for now we will have a max size for the key buckets. 

*/


// NOTE: PART HASH MAP ////

enum my_enum_hash_node_state
{
	node_state_empty,
	node_state_occupied,
	node_state_stale		
};

#define HASH_MAP_MAX_KEY_SIZE 64

struct hash_bucket_t
{	
	void *key;
	void *data;
	
	u32 key_size;
	my_enum_hash_node_state state;	
};

typedef u32 (*hash_function_signature)(void* /*key*/, u32 /*key size*/);

// TODO: add this to the hash_bucket_t
struct pair_t
{
	void *key;
	void *data;
};

struct hash_map_t
{
	hash_bucket_t *buckets;
	void* keys_chunk;
	void* data_chunk;
	hash_function_signature hash_function;
	
	u32 size;
	u32 data_size;
	u32 key_size;
	
	
	
	struct iterator_t
	{
		hash_bucket_t *buckets;
		u32 bucket_idx;
		u32 buckets_num;
		
		bool operator !=(iterator_t const& other) const
		{
			return bucket_idx != other.bucket_idx;
		}
		
		iterator_t& operator++()
		{				
			while((bucket_idx < buckets_num) && (buckets[bucket_idx].state != node_state_occupied))
			{
				bucket_idx++;
			}
			
			return *this;
		}
		
		// O - E - O -O - E  -> 5
		pair_t operator*()
		{
			pair_t result;
			result.key = buckets[bucket_idx].key;
			result.data = buckets[bucket_idx].data;
			
			bucket_idx++;
			
			return result;
		}				
	};
	
	iterator_t begin()
	{ 
		iterator_t it = { buckets, 0, size };
		return it;
	}
	iterator_t end()
	{ 		
		iterator_t it = { buckets, size, size };
		return it;
	}
	
};

internal_f u32
hash_map_probe(hash_map_t *_hash_map, u32 _from_idx, void *_key, u32 _key_size, void *_data);

global_f hash_map_t
hash_map_create(arena_t *_arena, u32 _size, u32 _key_size, u32 _data_size, hash_function_signature _hash_function)
{
	hash_map_t result;
	
	result.size = _size;
	result.data_size = _data_size;	
	result.key_size = _key_size != 0 
		? _key_size 
		: HASH_MAP_MAX_KEY_SIZE;
	
	
	// key chunk memory
	result.keys_chunk = push_size(_arena, result.key_size *  _size);
	bytes_set(result.keys_chunk, 0, result.key_size * _size);
	
	// data chunk memory
	result.data_chunk = push_size(_arena, result.data_size * _size);
	bytes_set(result.data_chunk, 0, result.data_size * _size);
	
	// memory for all the buckets
	result.buckets = push_array(_arena, _size, hash_bucket_t);
	bytes_set(result.buckets, 0, sizeof(hash_bucket_t) * _size);
	
	// Initializing the keys of the buckets
	u8* key_chunk_it = (u8*)result.keys_chunk;
	u8* key_data_it = (u8*)result.data_chunk;
	
	for(u32 idx = 0; idx < result.size; ++idx, key_chunk_it += result.key_size, key_data_it += result.data_size)
	{
		result.buckets[idx].key = key_chunk_it;
		result.buckets[idx].data = key_data_it;
	}
	
	result.hash_function = _hash_function;
	
	return result;
}

internal_f bool
hash_map_compare_keys(hash_map_t *_map, void *_key, u32 _key_size, u32 _bucket_idx)
{
	hash_bucket_t bucket = _map->buckets[_bucket_idx];
	if(bucket.key_size != _key_size)
	{
		return false;
	}
	
	return bytes_compare(bucket.key, _key, _key_size);	
}


internal_f void* 
hash_map_find_internal(hash_map_t *_map, void *_key, u32 _key_size, u32 *out_bucket_idx)
{
	void* result = 0;
	u32 hashed_id = (*(_map->hash_function))(_key, _key_size);
	MAYORANA_ASSERT(_map->size != 0);	
	
	u32 bucket_idx = hashed_id % _map->size;
	MAYORANA_ASSERT(bucket_idx < _map->size);
	
	u32 data_size = _map->data_size;
	hash_bucket_t *bucket = &_map->buckets[bucket_idx];
	
	switch(bucket->state)
	{		
		case node_state_occupied:
		{
			if(hash_map_compare_keys(_map, _key, _key_size, bucket_idx))
			{
				*out_bucket_idx = bucket_idx;
				return bucket->data;
			}
			
			// if not the same keys, then we just iterate until find the one we are looking for if existed
			// an empty slot or just return
		}
		
		case node_state_stale:
		{
			// TODO: HASH MAP scope this iteration search method
			// iterate until we find an empty bucket or the one we are looking for, since could 
			// have been probed when added.
			
			u32 idx = bucket_idx + 1;
			u32 idx_to_check = idx % _map->size; // after the last bucket comes the first
			while(idx_to_check != bucket_idx)
			{									
				hash_bucket_t *bucket_it = &_map->buckets[idx_to_check];
				switch(bucket_it->state)
				{
					case node_state_empty:
					{
						return 0;							
					}
					case node_state_occupied:
					{
						if(bytes_compare(_key, bucket_it->key, _key_size))
						{
							*out_bucket_idx = idx_to_check;
							return bucket_it->data;
						}
					}
					break;
                    
                    default:break;
				}
				
				++idx;	
				
				// safe wrap around
				idx_to_check = idx < _map->size 
					? idx
					: idx % _map->size;
				
			}
		}
		break;
		
		default:break;
	}
	
	return 0;
}


global_f void* 
hash_map_find(hash_map_t *_map, void *_key, u32 _key_size)
{
	u32 n = 0;
	void* found_data = hash_map_find_internal(_map, _key, _key_size, &n);	
	return found_data;
}

global_f void* 
hash_map_find_v(hash_map_t *_map, void *_key, u32 _key_size, u32 *out_idx)
{
	void* found_data = hash_map_find_internal(_map, _key, _key_size, out_idx);			
	return found_data;
}

/**
* We try to add the data with the specified key to the hash map.
* When iterating over the buckets, if the key is already in the map, we will replace it, if not
* we will probe and try either to replace or add.
* 
* @return memory ptr to the added data.
*/
global_f void* 
hash_map_add(hash_map_t *_map, void* _key, u32 _key_size, void* _new_data)
{	
	u32 found_idx = 0;
	void* found_data = hash_map_find_v(_map, _key, _key_size, &found_idx);
	if (found_data != 0)
	{		
		hash_bucket_t *target_bucket = &_map->buckets[found_idx];		
		bytes_copy(target_bucket->data, _new_data, _map->data_size);
		return target_bucket->data;
	}		
	
	u32 hashed_id = (*(_map->hash_function))(_key, _key_size);
	MAYORANA_ASSERT(_map->size != 0);	
	
	u32 bucket_idx = hashed_id % _map->size;
	MAYORANA_ASSERT(bucket_idx < _map->size);
	
	u32 data_size = _map->data_size;
	hash_bucket_t *bucket = &_map->buckets[bucket_idx];
	switch(bucket->state)
	{
		case node_state_stale:
		{			
			bucket->state = node_state_occupied;
			bucket->key_size = _key_size;
			bytes_copy(bucket->key, _key, _key_size);
			bytes_copy(bucket->data, _new_data, data_size);
			
			return bucket->data;
		}
		break;
		
		case node_state_occupied:
		{
			
			// if occupied and the keys are the same, then replace, if not, probe and try to either replace or add.
            
			if (hash_map_compare_keys(_map, _key, _key_size, bucket_idx))
			{
				// replace
				bytes_copy(bucket->data, _new_data, data_size);
			}			
			else
			{
				// probe
				
				u32 found_bucket_idx = hash_map_probe(_map, bucket_idx, _key, _key_size, _new_data);	
				if(found_bucket_idx != bucket_idx)
				{
					hash_bucket_t *target_bucket = &_map->buckets[found_bucket_idx];
					
					target_bucket->state = node_state_occupied;
					target_bucket->key_size = _key_size;
					bytes_copy(target_bucket->key, _key, _key_size);
					bytes_copy(target_bucket->data, _new_data, data_size);
					
					return target_bucket->data;
				}
			}
			
			
		}
		break;
		
		case node_state_empty:
		{
			hash_bucket_t *target_bucket = &_map->buckets[bucket_idx];
			
			target_bucket->state = node_state_occupied;
			target_bucket->key_size = _key_size;
			bytes_copy(target_bucket->key, _key, _key_size);
			bytes_copy(target_bucket->data, _new_data, data_size);
			
			return target_bucket->data;
		}
		break;
		
		default: break;
	}
	
	
	return 0;
}

global_f bool
hash_map_remove(hash_map_t *_map, void *_key, u32 _key_size)
{
	
	u32 key_idx = 0;
	void* found_data = hash_map_find_v(_map, _key, _key_size, &key_idx);
	if (found_data != 0)
	{
		_map->buckets[key_idx].state = node_state_stale;
		return true;
	}
	
	return false;
}


/** Iterate from  bucket to bucket until:
 - we find a free one.
 - we find a stale one.
 - we find an occupied bucket but with the same key, then we replace the data.
*/
internal_f u32 
hash_map_probe(hash_map_t *_hash_map, u32 _from_idx, void *_key, u32 _key_size, void *_data)
{
	u32 map_size = _hash_map->size;
	u32 idx = _from_idx + 1;
	idx = idx < map_size
		? idx
		: idx % map_size;
	
	u32 idx_to_check = idx;
	while(idx_to_check != _from_idx)
	{								
		hash_bucket_t bucket = _hash_map->buckets[idx_to_check];
		switch(bucket.state)
		{
			// At this point the key we know is not already present in the map.
			// so if a stale or an empty bucket is found, return that idx.
			case node_state_stale:
			case node_state_empty:
			{
				return idx_to_check;
			}
			case node_state_occupied:
			{
				if(hash_map_compare_keys(_hash_map, _key, _key_size, idx_to_check))
				{
					// they are the same, then REPLACE
					return idx_to_check;
				}
			}
			break;
			default: break;
		}
		
		
		idx++;
		idx_to_check = idx < map_size
			? idx
			: idx % map_size;
	}
	
	
	return _from_idx;
}



// NOTE: MACROS


#define GLUE_(a, b) a##b
#define GLUE(a, b) GLUE_(a, b)

// CREATE
#define HASH_MAP(arena, map_size, key_type, data_type, function) \
hash_map_create(arena, map_size, sizeof(key_type), sizeof(data_type), &function)

// Hash Map with the key as string <char* (fixed size), type>
#define HASH_MAP_STRING(arena, map_size, data_type, function) \
hash_map_create(arena, map_size, 30, sizeof(data_type), &function)

// Hash Map with a string as the key, but in this case with custom string size. <char*(custom size), type>
#define HASH_MAP_STRING_SPECIFIC(arena, map_size, string_key_size, data_type, function) \
hash_map_create(arena, map_size, string_key_size, sizeof(data_type), &function)


// ADD
#define HASH_MAP_ADD(map, key_type, data_type, key, data)                   \
do {                                                                        \
key_type  GLUE(_hash_key_, __LINE__)  = (key_type)(key);                \
data_type GLUE(_hash_data_, __LINE__) = (data_type)(data);              \
hash_map_add(&(map),(void*)&GLUE(_hash_key_, __LINE__), sizeof(key_type), (void*)&GLUE(_hash_data_, __LINE__)); \
} while (0)

#define HASH_MAP_ADD_GET(map, key_type, data_type, key, data, out)                   \
do {                                                                        \
key_type  GLUE(_hash_key_, __LINE__)  = (key_type)(key);                \
data_type GLUE(_hash_data_, __LINE__) = (data_type)(data);              \
out = (data_type*)hash_map_add(&(map),(void*)&GLUE(_hash_key_, __LINE__), sizeof(key_type), (void*)&GLUE(_hash_data_, __LINE__)); \
} while (0)

#define HASH_MAP_STR_ADD(map, key, data) \
do { \
char* GLUE(_to_add_key, __LINE__) = (char*)key; \
u32 GLUE(_to_add_size, __LINE__) = cstr_size(GLUE(_to_add_key, __LINE__)) + 1; \
hash_map_add(&map, GLUE(_to_add_key, __LINE__), GLUE(_to_add_size, __LINE__), (void*)data); \
}while(0)


// FIND
#define HASH_MAP_FIND(map, key_type, data_type, key, out_ptr) \
do{ \
key_type GLUE(hashed_key, key) = (key_type)key; \
out_ptr = (data_type*)hash_map_find(&map, &GLUE(hashed_key, key), sizeof(key_type)); \
} while(0)


#define HASH_MAP_STR_FIND(map, data_type, key, out_ptr) \
do{ \
char* GLUE(_to_add_key, __LINE__) = (char*)key; \
u32 GLUE(_to_add_size, __LINE__) = cstr_size(GLUE(_to_add_key, __LINE__)) + 1;		\
data_type* GLUE(_to_find_data, __LINE__) = (data_type*)out_ptr; \
out_ptr = (data_type*)hash_map_find(&map, GLUE(_to_add_key, __LINE__), GLUE(_to_add_size, __LINE__)); \
}while(0)

#define HASH_MAP_FIND_STRING(map, buffer) \
hash_map_find(&map, buffer, cstr_size(buffer) + 1);

// REMOVE
#define HASH_MAP_REMOVE(map, key) \
hash_map_remove(&map, &key, sizeof(key))


// HASH FUNCTIONS


global_f u32
hash_function_string(void* key, u32 key_size)
{
	string_t* string = (string_t*)key;
	return string->size;
}

global_f u32
hash_function_c_string(void* key, u32 key_size)
{
	char* buff = (char*)key;
	return cstr_size(buff);
}


global_f u32
hash_function_u32(void* key, u32 key_size)
{
	u32* value = (u32*)key;
	
	return *value;
}

// NOTE: PART HASH MAP END


// MAYORANA C++ API
#ifdef __cplusplus

#if defined(_WINDOWS) || defined(_LINUX) || defined(_APPLE)

#ifdef _WINDOWS
#include <processthreadsapi.h>
#endif // _WINDOWS

#if defined(_LINUX) || defined(_APPLE)
#include <pthread.h>
#endif // _LINUX || _APPLE

// Converts an LValue Ref to an RValue Ref.
template<typename T>
T&& Move(T& val)
{
	return static_cast<T&&>(val);
}

/////////////////////////
//// PART: Multi-Threading
/////////////////////////

typedef void (*thread_function_t)(void*);

/** The calling thread sleeps at least this long. */
global_f void
thread_sleep(u32 _milliseconds)
{
#ifdef _WINDOWS
	Sleep(_milliseconds);
#elif defined(_LINUX) || defined(_APPLE)
	usleep(_milliseconds * 1000);
#endif
}

struct thread_args
{
	string_t thread_name;
	void* user_data;
	thread_function_t user_function;
};

#ifdef _WINDOWS
DWORD thread_main(LPVOID _data)
#elif defined(_LINUX) || defined(_APPLE)
void* thread_main(void* _data)
#endif
{
	thread_args* args = (thread_args*)_data;
	if (!args->thread_name.is_empty())
	{
#ifdef _WINDOWS
		wchar_t buffer[256] = {};
		int count = MultiByteToWideChar(CP_UTF8, 0, STRING_CONTENT(args->thread_name), -1, buffer, 256);
		HRESULT hr = SetThreadDescription(GetCurrentThread(), buffer);
#endif // _WINDOWS
#ifdef _APPLE
		// macOS only names the calling thread, which this is. Up to 63 chars.
		char buffer[64] = {};
		char *name = STRING_CONTENT(args->thread_name);
		u32 length = (args->thread_name.size < 63) ? (u32)args->thread_name.size : 63;
		for(u32 idx = 0;
			idx < length;
			++idx)
		{
			buffer[idx] = name[idx];
		}
		pthread_setname_np(buffer);
#endif // _APPLE
	}

	args->user_function(args->user_data);

#ifdef _WINDOWS
	return 0;
#elif defined(_LINUX) || defined(_APPLE)
	return NULL;
#endif
}

class mythread_t;

global_f void
end_thread(mythread_t *thread, bool b_should_join);

global_f void
start_thread(mythread_t *thread, arena_t* _arena, string_t _name, thread_function_t _user_function, void* _user_data);

class mythread_t
{
    public:
	mythread_t() = default;
	mythread_t(mythread_t const&) = delete;	
	mythread_t& operator=(mythread_t const&) = delete;
	
	
	mythread_t(mythread_t&& rvalue)
	{		
		*this = Move(rvalue);
	}
	
	mythread_t& operator= (mythread_t&& rvalue)
	{
		arena = rvalue.arena;
		thread_function = rvalue.thread_function;
		name = rvalue.name;
		handle = rvalue.handle;
#ifdef _WINDOWS
		id = rvalue.id;
		rvalue.id = 0;
#endif

		rvalue.arena = 0;
		rvalue.thread_function = 0;
		rvalue.name = string_t();
		rvalue.handle = 0;
		
		return *this;
	}
	
	void join()
	{
#ifdef _WINDOWS
		WaitForSingleObject(handle, INFINITE);
#elif defined(_LINUX) || defined(_APPLE)
		pthread_join(handle, NULL);
#endif
	}

#ifdef _WINDOWS
	LPDWORD id = 0;
	HANDLE handle = 0;
#elif defined(_LINUX) || defined(_APPLE)
	pthread_t handle = 0;
#endif
	string_t name;
	
	thread_function_t thread_function;	
	arena_t *arena = 0;
};

global_f void
start_thread(mythread_t *thread, arena_t* _arena, string_t _name, thread_function_t _user_function, void* _user_data)
{
	thread->arena = _arena;
	thread->thread_function = _user_function;
	thread->name = _name;
	
	if (!thread->thread_function)
	{
		MAYORANA_LOG("There is no function assocaited with this thread, check it...");
	}
	
	thread_args* args = (thread_args*)push_size(thread->arena, sizeof(thread_args));
	args->user_function = thread->thread_function;
	args->thread_name = thread->name;
	args->user_data = _user_data;
	
#ifdef _WINDOWS
	LPDWORD this_id = 0;
	thread->handle = CreateThread(0, 0, &thread_main, args, 0, this_id);
	if(thread->handle != 0)
	{
		thread->id = this_id;
	}
#elif defined(_LINUX) || defined(_APPLE)
	pthread_create(&thread->handle, NULL, thread_main, args);
#endif
}


global_f void
end_thread(mythread_t *thread, bool b_should_join)
{	
	if(b_should_join)
	{
		thread->join();
	}
	
#ifdef _WINDOWS
	if(thread->handle)
	{
		CloseHandle(thread->handle);
		thread->handle = 0;
	}
#elif defined(_LINUX) || defined(_APPLE)
	if(!b_should_join)
	{
		pthread_detach(thread->handle);
	}
	thread->handle = 0;
#endif
}

/////// MUTUAL EXCLUSIVE OBJECT ///////////

/**
 * Custom Critical Section Wrapper wrapper, lock_guard like.
*
*  TODO: What if we delete a crit section and we have not unlocked when locked.???
*
 */
class critical_section_t
{
    public:
	critical_section_t()
	{
#ifdef _WINDOWS
		InitializeCriticalSection(&this_section);
#elif defined(_LINUX) || defined(_APPLE)
		pthread_mutex_init(&this_section, NULL);
#endif
	};

	critical_section_t(critical_section_t const&) = delete;
	critical_section_t& operator =(critical_section_t const&) = delete;
	critical_section_t(critical_section_t&& _rvalue) = delete;

	~critical_section_t()
	{
#ifdef _WINDOWS
		DeleteCriticalSection(&this_section);
#elif defined(_LINUX) || defined(_APPLE)
		pthread_mutex_destroy(&this_section);
#endif
	}

	void lock()
	{
#ifdef _WINDOWS
		EnterCriticalSection(&this_section);
#elif defined(_LINUX) || defined(_APPLE)
		pthread_mutex_lock(&this_section);
#endif
	}

	// True if the lock has been acquired.
	bool try_lock()
	{
#ifdef _WINDOWS
		return !(TryEnterCriticalSection(&this_section) == 0);
#elif defined(_LINUX) || defined(_APPLE)
		return pthread_mutex_trylock(&this_section) == 0;
#endif
	}

	void unlock()
	{
#ifdef _WINDOWS
		LeaveCriticalSection(&this_section);
#elif defined(_LINUX) || defined(_APPLE)
		pthread_mutex_unlock(&this_section);
#endif
	}

    private:

#ifdef _WINDOWS
	CRITICAL_SECTION this_section;
#elif defined(_LINUX) || defined(_APPLE)
	pthread_mutex_t this_section;
#endif
};


// Lock wrapper for critical sections to sync the access to shared data among different threads.
// Waits for the section and owns it until the end of the scope (or until unlock).
class scoped_lock_t
{
    public:
	scoped_lock_t(critical_section_t *_section)
	{
		this_section = _section;
		this_section->lock();
		bOwnsLock = true;
	}

	scoped_lock_t(scoped_lock_t const&) = delete;
	scoped_lock_t& operator =(scoped_lock_t const&) = delete;

	~scoped_lock_t()
	{
		unlock();
	}

	void unlock()
	{
		if(bOwnsLock)
		{
			bOwnsLock = false;
			this_section->unlock();
		}
	}

	public:

	bool bOwnsLock = false;

	private:
	critical_section_t *this_section;
};


///////////////////////////////////
////////// Platform Atomics ///////

global_f void
MY_MemoryBarrier()
{
#ifdef _WINDOWS
	MemoryBarrier();
#elif defined(_LINUX) || defined(_APPLE)
	__sync_synchronize();
#endif
}

global_f s32
MY_InterlockedIncrement(volatile u32* value)
{
#ifdef _WINDOWS
	return (s32)InterlockedIncrement((volatile LONG*)value);
#elif defined(_LINUX) || defined(_APPLE)
	return (s32)__sync_add_and_fetch(value, 1);
#endif
}

global_f s32
MY_InterlockedCompareExchange(volatile u32* dest, u32 exchange, u32 comparand)
{
#ifdef _WINDOWS
	return (s32)InterlockedCompareExchange((volatile LONG*)dest, (LONG)exchange, (LONG)comparand);
#elif defined(_LINUX) || defined(_APPLE)
	return (s32)__sync_val_compare_and_swap(dest, comparand, exchange);
#endif
}

///////////////////////////////////
////////// Task Manager //////////


/* The intention of this class is to have a manager that has differentworker threads that we can use to 
 * assingn different tasks, by doing so, we can have 2 modes:
 * 
 * 1 - workers are sleeping and then we wake them up
 * 2 - workers are spinning around and when a job is detected, they take the tasks.
*/

volatile bool bJobsActive = true;

global_f void 
JobLoop(void *data);

typedef void (*job_t)(void*);

struct job_node_t
{
	job_t job;
	void* user_data;
	s32 id = -1;
};

//// TODO, I have to reset the tail and head once the jobs have finished or find a way of resetting them, u32 wrapping?
class job_manager_t
{
	public:
	job_manager_t() = default;
	job_manager_t(const job_manager_t&) = delete;
	job_manager_t& operator = (const job_manager_t&) = delete;
	
	void init(arena_t *_arena, u32 _workers_num, u32 _max_jobs)
	{
		max_jobs = _max_jobs;
		workers_num = _workers_num;
		
		// Jobs
		jobs = (job_node_t*)push_size(_arena, sizeof(job_node_t) * max_jobs);
		workers = (mythread_t*)push_size(_arena, sizeof(mythread_t) * workers_num);
		
		// Wokers
		for(u32 i = 0; i < workers_num; ++i)
		{
			string_t name = STRING_C(_arena, "worker%i", i);
			
			mythread_t new_thread;
			start_thread(&new_thread, _arena,  name, JobLoop, this);
			
			workers[i] = Move(new_thread);
		}
	}
    
	void PushJob(job_t _job, void* user_data)
	{	
		
		u32 current_tail = tail;
		u32 current_head = head;
		
		if(current_tail - current_head >= max_jobs)
		{
			while(tail - head >= max_jobs)
			{				
				thread_sleep(0); // full: let the workers run
			}
			
			current_tail = tail;
		}
		
		u32 index = current_tail % max_jobs;
		
		jobs[index].job = _job;
		jobs[index].user_data = user_data;
		jobs[index].id = current_tail;
		
		MY_MemoryBarrier(); // ensuring job is visible before tail moves, since the other way around could cause
		// a thread to take a job that is empty.

		tail = current_tail + 1;
		MY_InterlockedIncrement(&requested_jobs);
	}

	void CompleteJob(job_node_t *_job)
	{
		//console_print((char*)"worker %i has finished the job \n", _job->id);
		MY_InterlockedIncrement(&completed_jobs);
	}
	
	bool IsQueueEmpty()
	{
		return requested_jobs == completed_jobs && tail == head;
	}
	
	
	// Worker threads
	mythread_t *workers = 0;
	u32 workers_num = 0;
	
	// Jobs
	job_node_t *jobs = 0;
	u32 max_jobs = 0;
	volatile u32 head = 0;
	volatile u32 tail = 0;
	
	volatile u32 requested_jobs = 0;
	volatile u32 completed_jobs = 0;
	
};


global_f void
ResetJobManager(job_manager_t *manager)
{
	
}

global_f bool
IsJobManagerBusy(job_manager_t *manager)
{
	return manager->completed_jobs != manager->requested_jobs;
}

global_f void
JobManagerShutDown(job_manager_t *manager)
{
	bJobsActive = false;
	
	for (u32 i = 0; i < manager->workers_num; ++i)
    {
        end_thread(&manager->workers[i], true);
    }
}

global_f void 
JobLoop(void *data)
{
	job_manager_t *_manager = (job_manager_t*)data;
	
	while (bJobsActive)
	{
		u32 current_head = _manager->head;
		u32 current_tail = _manager->tail;
		
		// TODO: what if we wrapp around u32
		if (current_head >= current_tail)
		{
			thread_sleep(1);
			continue;
		}

		// 2 threads see that there is a job at the idx 2 and here we compare if when getting the head, this worker still
		// has the same head, if not, then that means another thread has taken it.
		if (MY_InterlockedCompareExchange(
									   &_manager->head, // this
									   current_head + 1, // change to this if comparison is right
									   current_head) /* comparing to this */ == (s32)current_head)
		{
			u32 wrapped = current_head % _manager->max_jobs;
			job_node_t* job_node = &_manager->jobs[wrapped];
			
			job_node->job(job_node->user_data);
			_manager->CompleteJob(job_node);
		}
	}
}

#endif // _WINDOWS || _LINUX || _APPLE
#endif // __cplusplus



// PART: FILE I/O
/** The whole file in the arena. False if it can not be opened or read, or does not fit: then the arena is as it was. */
internal_f bool
read_file_bytes(arena_t *_arena, char *_file_name, u64 _extra_bytes, buffer_t *_out)
{
	u64 used_before = _arena->used;
	u64 size = 0;
	u64 total = 0;
	bool b_result = false;

#ifdef _WINDOWS
	HANDLE file = CreateFileA(_file_name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	if(file == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	LARGE_INTEGER file_size = {};
	if(GetFileSizeEx(file, &file_size))
	{
		size = (u64)file_size.QuadPart;
		b_result = true;
	}
#else
	int file = open(_file_name, O_RDONLY);
	if(file < 0)
	{
		return false;
	}

	s64 end = (s64)lseek(file, 0, SEEK_END);
	if((end >= 0) && (lseek(file, 0, SEEK_SET) == 0))
	{
		size = (u64)end;
		b_result = true;
	}
#endif // _WINDOWS

	if(b_result && (size + _extra_bytes > _arena->size - _arena->used))
	{
		b_result = false;
	}

	if(b_result)
	{
		_out->size = size;
		_out->data = (u8*)push_size(_arena, size + _extra_bytes);

		// A read can give less than what was asked, so until the end.
		while(b_result && (total < size))
		{
			u64 left = size - total;
			u32 chunk = (left > Megabyte(64)) ? Megabyte(64) : (u32)left;
#ifdef _WINDOWS
			DWORD got = 0;
			b_result = ReadFile(file, _out->data + total, chunk, &got, 0) && (got > 0);
#else
			s64 got = (s64)read(file, _out->data + total, chunk);
			b_result = (got > 0);
#endif // _WINDOWS
			if(b_result)
			{
				total += (u64)got;
			}
		}
	}

#ifdef _WINDOWS
	CloseHandle(file);
#else
	close(file);
#endif // _WINDOWS

	if(!b_result)
	{
		_arena->used = used_before;
		_out->data = 0;
		_out->size = 0;
	}
	return b_result;
}

/** A text file and a 0 after it (size counts the 0), with the line ends as \n. If it can not be read: no data, size 0. */
global_f buffer_t
read_file_and_add_null_at_end(arena_t *_arena, char *_file_name)
{
	buffer_t result = {0, 0};
	if(!read_file_bytes(_arena, _file_name, 1, &result))
	{
		return result;
	}

	// Windows line ends, \r\n, to \n.
	u64 length = 0;
	for(u64 idx = 0; idx < result.size; ++idx)
	{
		if((result.data[idx] == '\r') && (idx + 1 < result.size) && (result.data[idx + 1] == '\n'))
		{
			continue;
		}
		result.data[length++] = result.data[idx];
	}
	result.data[length] = 0;
	result.size = length + 1;

	return result;
}



// PART: REFLECTION

// Unsigned

void printer_u8(char* name, void* data)
{
    u8* value = (u8*)data;
    console_print((char*)"%s: %u\n", name, *value);
}

void printer_u16(char* name, void* data)
{
    u16* value = (u16*)data;
    console_print((char*)"%s: %u\n", name, *value);
}

void printer_u32(char* name, void* data)
{
    u32* value = (u32*)data;
    console_print((char*)"%s: %u\n", name, *value);
}

void printer_u64(char* name, void* data)
{
    u64* value = (u64*)data;
    console_print((char*)"%s: %llu\n", name, *value);
}


// Signed

void printer_s8(char* name, void* data)
{
    s8* value = (s8*)data;
    console_print((char*)"%s: %d\n", name, *value);
}

void printer_s16(char* name, void* data)
{
    s16* value = (s16*)data;
    console_print((char*)"%s: %d\n", name, *value);
}

void printer_s32(char* name, void* data)
{
    s32* value = (s32*)data;
    console_print((char*)"%s: %d\n", name, *value);
}

void printer_s64(char* name, void* data)
{
    s64* value = (s64*)data;
    console_print((char*)"%s: %lld\n", name, *value);
}


// Floating

void printer_f32(char* name, void* data)
{
    f32* value = (f32*)data;
    console_print((char*)"%s: %f\n", name, *value);
}

void printer_f64(char* name, void* data)
{
    f64* value = (f64*)data;
    console_print((char*)"%s: %f\n", name, *value);
}


// Bool

void printer_bool(char* name, void* data)
{
    bool* value = (bool*)data;
    console_print((char*)"%s: %s\n", name, *value ? "true" : "false");
}

void printer_string_t(char* name, void* data)
{
    string_t* value = (string_t*)data;
    console_print((char*)"%s: %s\n", name, *(*value));
}

void printer_buffer_t(char* name, void* data)
{
    buffer_t* value = (buffer_t*)data;
    console_print((char*)"%s: size=%llu\n", name, value->size);
}
