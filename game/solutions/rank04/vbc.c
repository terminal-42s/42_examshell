//# headers | Headers & globals
//! Two headers, a global cursor into the expression, a global error flag, and the three parser prototypes.
//? Header for isdigit
#include <ctype.h>
//? Header for printf
#include <stdio.h>

//? The cursor: where we are in the expression || Global, so every parser moves the same one.
char *s;
//? Set to 1 once an error was printed || Stops the parsers from printing a second message.
int error = 0;

//? Prototype: a digit or a group in parentheses
int ft_factor(void);
//? Prototype: factors joined by '*'
int ft_product(void);
//? Prototype: products joined by '+'
int ft_sum(void);

//# unexpected | unexpected()
//! Print the error for a char, or the end-of-input message for '\0'.
//? Declare: the char that was not expected
void unexpected(char c)
{
//? A real char?
	if (c)
//? Name it
		printf("Unexpected token '%c'\n", c);
//? '\0' means the input ended
	else
//? The end-of-input message
		printf("Unexpected end of input\n");
}

//# ft_fail | ft_fail()
//! One call for "this char is wrong": print it, raise the flag, give back a dummy 0.
//? Declare: returns an int so a parser can return it directly
int ft_fail(void)
{
//? Complain about the current char
	unexpected(*s);
//? Remember that we failed
	error = 1;
//? Any value: it will be ignored
	return (0);
}

//# ft_factor | ft_factor()
//! A factor is one digit, or a whole sum inside parentheses that must close. Anything else fails.
//? Declare: read one factor
int ft_factor(void)
{
//? The value of a group
	int n = 0;

//? A digit?
	if (isdigit((unsigned char)*s))
//? Its value, and step past it || *s++ reads the char, then moves the cursor.
		return (*s++ - '0');
//? An opening parenthesis?
	if (*s == '(')
	{
//? Step past it
		s++;
//? Read the whole sum inside || This recursion is what lets groups nest.
		n = ft_sum();
//? Did the inside fail?
		if (error)
//? Stop: the message is already printed
			return (0);
//? Is the group not closed?
		if (*s != ')')
		{
//? Did the input end?
			if (*s == '\0')
//? Then the '(' was never closed
				unexpected('(');
//? Some other char is in the way
			else
//? Name it
				unexpected(*s);
//? Remember that we failed
			error = 1;
//? Stop
			return (0);
		}
//? Step past the ')'
		s++;
//? The group's value
		return (n);
	}
//? Neither a digit nor '('
	return (ft_fail());
}

//# ft_product | ft_product()
//! A product is factors joined by '*'. Stop as soon as an error is raised.
//? Declare: read a product
int ft_product(void)
{
//? Start with one factor
	int a = ft_factor();

//? While nothing failed and a '*' follows
	while (!error && *s == '*')
	{
//? Step past the '*'
		s++;
//? Multiply by the next factor
		a *= ft_factor();
	}
//? The product
	return (a);
}

//# ft_sum | ft_sum()
//! Same shape one level up: products joined by '+'. Since a sum is made of products, '*' binds tighter than '+'.
//? Declare: read a sum
int ft_sum(void)
{
//? Start with one product
	int a = ft_product();

//? While nothing failed and a '+' follows
	while (!error && *s == '+')
	{
//? Step past the '+'
		s++;
//? Add the next product
		a += ft_product();
	}
//? The sum
	return (a);
}

//# main | main()
//! Parse the whole argument. Fail on an error or on anything left over, otherwise print the result.
//? Start main with the argument count and values
int main(int argc, char **argv)
{
//? The value of the expression
	int result;

//? Not exactly one argument?
	if (argc != 2)
//? Exit with 1
		return (1);
//? Point the cursor at the start of the expression
	s = argv[1];
//? Parse everything as one sum
	result = ft_sum();
//? Did parsing fail?
	if (error)
//? The message is printed: exit with 1
		return (1);
//? Anything left over, like a stray ')'?
	if (*s)
	{
//? Name it
		unexpected(*s);
//? Exit with 1
		return (1);
	}
//? Print the result
	printf("%d\n", result);
//? Success
	return (0);
}
