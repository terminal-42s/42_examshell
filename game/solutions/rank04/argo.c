//# headers | Headers & json types | given
//! Given by the exam: headers, the json and pair types, and two prototypes.
#include <stdio.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h> // change this to <stdlib.h>


typedef struct	json {
	enum {
		MAP,
		INTEGER,
		STRING
	} type;
	union {
		struct {
			struct pair	*data;
			size_t		size;
		} map;
		int	integer;
		char	*string;
	};
}	json;

typedef struct	pair {
	char	*key;
	json	value;
}	pair;

void	free_json(json j);
int	argo(json *dst, FILE *stream);

//# protos | Prototypes
//! Your own functions call each other (a map holds values, a value can be a map), so declare them up front.
//? Prototype: parse any value
int	parse_value(json *dst, FILE *stream);

//# helpers | peek · unexpected · accept · expect · free_json · serialize | given
//! Given by the exam: look at the next char, print the error, take an expected char, free and print the tree.
int	peek(FILE *stream)
{
	int	c = getc(stream);
	ungetc(c, stream);
	return c;
}

void	unexpected(FILE *stream)
{
	if (peek(stream) != EOF)
		printf("unexpected token '%c'\n", peek(stream));
	else
		printf("unexpected end of input\n");
}

int	accept(FILE *stream, char c)
{
	if (peek(stream) == c)
	{
		(void)getc(stream);
		return 1;
	}
	return 0;
}

int	expect(FILE *stream, char c)
{
	if (accept(stream, c))
		return 1;
	unexpected(stream);
	return 0;
}

void	free_json(json j)
{
	switch (j.type)
	{
		case MAP:
			for (size_t i = 0; i < j.map.size; i++)
			{
				free(j.map.data[i].key);
				free_json(j.map.data[i].value);
			}
			free(j.map.data);
			break ;
		case STRING:
			free(j.string);
			break ;
		default:
			break ;
	}
}

void	serialize(json j)
{
	switch (j.type)
	{
		case INTEGER:
			printf("%d", j.integer);
			break ;
		case STRING:
			putchar('"');
			for (int i = 0; j.string[i]; i++)
			{
				if (j.string[i] == '\\' || j.string[i] == '"')
					putchar('\\');
				putchar(j.string[i]);
			}
			putchar('"');
			break ;
		case MAP:
			putchar('{');
			for (size_t i = 0; i < j.map.size; i++)
			{
				if (i != 0)
					putchar(',');
				serialize((json){.type = STRING, .string = j.map.data[i].key});
				putchar(':');
				serialize(j.map.data[i].value);
			}
			putchar('}');
			break ;
	}
}

//# parse_int | parse_int()
//! Numbers: let fscanf read a whole %d. If it cannot, the next char is unexpected.
//? Declare: fill dst from the stream
int	parse_int(json *dst, FILE *stream)
{
//? Where fscanf puts the number
	int	n;

//? Read one int; did fscanf fail to read exactly one? || fscanf returns how many values it filled.
	if (fscanf(stream, "%d", &n) != 1)
	{
//? Complain about the char we are stuck on
		unexpected(stream);
//? Failure
		return (-1);
	}
//? This value is a number
	dst->type = INTEGER;
//? Store it
	dst->integer = n;
//? Success
	return (1);
}

//# parse_str | parse_str()
//! Strings: skip the opening quote, copy chars until the closing quote. A backslash means "take the next char as it is". EOF anywhere is an error.
//? Declare: return a new string, or NULL on error
char	*parse_str(FILE *stream)
{
//? The text so far: nothing yet || realloc(NULL, n) works like malloc.
	char	*s = NULL;
//? A spare pointer for realloc's result
	char	*tmp;
//? How many chars are stored
	size_t	len = 0;
//? The char being read: int so it can hold EOF
	int		c;

//? Take the opening quote
	getc(stream);
//? Read until the closing quote
	while (1)
	{
//? Next char
		c = getc(stream);
//? The closing quote ends the string
		if (c == '"')
//? Leave the loop
			break ;
//? A backslash escapes the next char
		if (c == '\\')
//? So take that one instead || Covers \" and \\, the only escapes asked for.
			c = getc(stream);
//? Input ended inside the string?
		if (c == EOF)
		{
//? Prints "unexpected end of input"
			unexpected(stream);
//? Drop what we built
			free(s);
//? Failure
			return (NULL);
		}
//? Grow by one char, plus room for the '\0'
		tmp = realloc(s, len + 2);
//? Out of memory?
		if (!tmp)
		{
//? Drop what we built
			free(s);
//? Failure
			return (NULL);
		}
//? Keep the bigger block
		s = tmp;
//? Store the char
		s[len++] = c;
//? Keep it terminated
		s[len] = '\0';
	}
//? An empty string "" never allocated: make one || serialize needs a real string, even empty.
	if (!s)
//? One byte, already '\0'
		s = calloc(1, 1);
//? Hand it back
	return (s);
}

//# parse_map_start | parse_map() · start
//! Maps: start empty and valid (so free_json is safe at any point), take '{', and accept '{}' right away.
//? Declare: fill dst with a map
int	parse_map(json *dst, FILE *stream)
{
//? A spare pointer for realloc's result
	pair	*tmp;
//? The key being read
	char	*key;

//? This value is a map
	dst->type = MAP;
//? With no pairs
	dst->map.data = NULL;
//? Zero of them
	dst->map.size = 0;
//? Take the '{'
	getc(stream);
//? Is the map closed straight away?
	if (accept(stream, '}'))
//? Empty map: success
		return (1);

//# parse_map_loop | parse_map() · pairs
//! Each pair is "key", ':', value. Only count a pair once its value parsed, so free_json never sees half a pair. After it: '}' ends, ',' continues.
//? One pair per turn
	while (1)
	{
//? A key must start with a quote
		if (peek(stream) != '"')
		{
//? Complain about whatever is there instead
			unexpected(stream);
//? Failure
			return (-1);
		}
//? Read the key
		key = parse_str(stream);
//? Did that fail?
		if (!key)
//? The error was already printed
			return (-1);
//? Is there no ':' after the key? || expect prints the error itself.
		if (!expect(stream, ':'))
		{
//? The key is not in the map yet: free it here
			free(key);
//? Failure
			return (-1);
		}
//? Make room for one more pair
		tmp = realloc(dst->map.data, (dst->map.size + 1) * sizeof(pair));
//? Out of memory?
		if (!tmp)
		{
//? Free the key
			free(key);
//? Failure
			return (-1);
		}
//? Keep the bigger array || data stays valid if realloc fails, so free_json can still clean it.
		dst->map.data = tmp;
//? Store the key in the new slot
		dst->map.data[dst->map.size].key = key;
//? Parse the value; did it fail?
		if (parse_value(&dst->map.data[dst->map.size].value, stream) == -1)
		{
//? Free whatever part of the value was built || parse_value always sets a type first, so this is safe.
			free_json(dst->map.data[dst->map.size].value);
//? And the key
			free(key);
//? Failure
			return (-1);
		}
//? Now the pair is complete: count it
		dst->map.size++;
//? End of the map?
		if (accept(stream, '}'))
//? Success
			return (1);
//? Otherwise a comma must follow
		if (!expect(stream, ','))
//? expect already printed the error
			return (-1);
	}
}

//# parse_value | parse_value()
//! Look at the first char and pick the parser: '"' string, '{' map, digit or '-' number. Anything else is unexpected.
//? Declare: fill dst with any value
int	parse_value(json *dst, FILE *stream)
{
//? Look at the next char without taking it
	int	c = peek(stream);

//? A safe type first: freeing an INTEGER does nothing || So the caller can always free_json on failure.
	dst->type = INTEGER;
//? A string?
	if (c == '"')
	{
//? Read it
		dst->string = parse_str(stream);
//? Did that fail?
		if (!dst->string)
//? Failure
			return (-1);
//? Only now is it a STRING
		dst->type = STRING;
//? Success
		return (1);
	}
//? A map?
	if (c == '{')
//? Parse it
		return (parse_map(dst, stream));
//? A number?
	if (isdigit(c) || c == '-')
//? Parse it
		return (parse_int(dst, stream));
//? Anything else (including EOF) is unexpected
	unexpected(stream);
//? Failure
	return (-1);
}

//# argo | argo()
//! Parse one value, then make sure nothing is left over.
//? Declare the function the exam asks for
int	argo(json *dst, FILE *stream)
{
//? Parse one value; did it fail?
	if (parse_value(dst, stream) == -1)
//? Failure
		return (-1);
//? Is there anything after it?
	if (peek(stream) != EOF)
	{
//? That extra char is unexpected
		unexpected(stream);
//? Failure: main frees dst
		return (-1);
	}
//? Success
	return (1);
}

//# main | main() | given
//! Given by the exam: open the file, parse it, print it back.
int	main(int argc, char **argv)
{
	if (argc != 2)
		return 1;
	char *filename = argv[1];
	FILE *stream = fopen(filename, "r");
	json	file;
	if (argo (&file, stream) != 1)
	{
		free_json(file);
		return 1;
	}
	serialize(file);
	printf("\n");
}
