#include "ScriptedVariables.h"
#include "Log.h"
#include <cctype>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace
{
// Plain recursive descent over + - * / and parentheses. Names are variables (written without the @ inside @[ ]).
class Calculator
{
  public:
	Calculator(std::string theExpression, const std::map<std::string, double>& theVariables): expression(std::move(theExpression)), variables(theVariables) {}

	[[nodiscard]] double calculate()
	{
		const auto result = sum();
		skipWhitespace();
		if (position < expression.size())
			throw std::runtime_error("unexpected " + expression.substr(position));
		return result;
	}

  private:
	void skipWhitespace()
	{
		while (position < expression.size() && std::isspace(static_cast<unsigned char>(expression[position])))
			++position;
	}

	[[nodiscard]] double sum()
	{
		auto result = product();
		while (true)
		{
			skipWhitespace();
			if (position >= expression.size() || (expression[position] != '+' && expression[position] != '-'))
				return result;
			const auto operation = expression[position++];
			const auto operand = product();
			result = operation == '+' ? result + operand : result - operand;
		}
	}

	[[nodiscard]] double product()
	{
		auto result = factor();
		while (true)
		{
			skipWhitespace();
			if (position >= expression.size() || (expression[position] != '*' && expression[position] != '/'))
				return result;
			const auto operation = expression[position++];
			const auto operand = factor();
			if (operation == '/' && operand == 0.0)
				throw std::runtime_error("division by zero");
			result = operation == '*' ? result * operand : result / operand;
		}
	}

	[[nodiscard]] double factor()
	{
		skipWhitespace();
		if (position >= expression.size())
			throw std::runtime_error("expression ends too soon");
		if (expression[position] == '-')
		{
			++position;
			return -factor();
		}
		if (expression[position] == '(')
			return parenthesized();
		if (std::isdigit(static_cast<unsigned char>(expression[position])) || expression[position] == '.')
			return number();
		return variable();
	}

	// Starts at the (.
	[[nodiscard]] double parenthesized()
	{
		++position;
		const auto result = sum();
		skipWhitespace();
		if (position >= expression.size() || expression[position] != ')')
			throw std::runtime_error("missing )");
		++position;
		return result;
	}

	[[nodiscard]] double number()
	{
		std::size_t length = 0;
		const auto result = std::stod(expression.substr(position), &length);
		position += length;
		return result;
	}

	[[nodiscard]] double variable()
	{
		const auto start = position;
		while (position < expression.size() &&
				 (std::isalnum(static_cast<unsigned char>(expression[position])) || expression[position] == '_' || expression[position] == '@'))
			++position;
		if (start == position)
			throw std::runtime_error("unexpected " + expression.substr(position));
		auto name = expression.substr(start, position - start);
		if (name.starts_with('@'))
			name = name.substr(1);
		if (const auto& variable = variables.find(name); variable != variables.end())
			return variable->second;
		throw std::runtime_error("unknown variable " + name);
	}

	std::string expression;
	const std::map<std::string, double>& variables;
	std::size_t position = 0;
};

[[nodiscard]] bool isNameCharacter(const char character)
{
	return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
}

[[nodiscard]] bool isSpace(const char character)
{
	return std::isspace(static_cast<unsigned char>(character));
}

[[nodiscard]] std::string formatNumber(const double number)
{
	std::stringstream formatted;
	formatted.precision(6);
	formatted << number;
	return formatted.str();
}

// Reads @[ math ] or @name starting at the @, moves past it and tells us what number it is. Throws on nonsense.
[[nodiscard]] double readValue(const std::string& script, std::size_t& position, const std::map<std::string, double>& variables)
{
	if (position + 1 < script.size() && script[position + 1] == '[')
	{
		const auto end = script.find(']', position);
		if (end == std::string::npos)
			throw std::runtime_error("unterminated @[");
		const auto expression = script.substr(position + 2, end - position - 2);
		position = end + 1;
		return Calculator(expression, variables).calculate();
	}
	const auto start = ++position;
	while (position < script.size() && isNameCharacter(script[position]))
		++position;
	const auto name = script.substr(start, position - start);
	if (const auto& variable = variables.find(name); variable != variables.end())
		return variable->second;
	throw std::runtime_error("unknown variable @" + name);
}

// Where a quoted string or a comment starting here ends.
[[nodiscard]] std::size_t findVerbatimEnd(const std::string& script, const std::size_t position)
{
	const auto quoted = script[position] == '"';
	const auto end = quoted ? script.find('"', position + 1) : script.find('\n', position);
	if (end == std::string::npos)
		return script.size();
	return quoted ? end + 1 : end;
}

struct Definition
{
	std::string name;
	std::size_t valueStart = 0;
};

// Where the name starting here ends.
[[nodiscard]] std::size_t skipName(const std::string& script, std::size_t position)
{
	while (position < script.size() && isNameCharacter(script[position]))
		++position;
	return position;
}

// Where the whitespace starting here ends.
[[nodiscard]] std::size_t skipSpaces(const std::string& script, std::size_t position)
{
	while (position < script.size() && isSpace(script[position]))
		++position;
	return position;
}

// Is there a lone = here, not an ==?
[[nodiscard]] bool isAssignment(const std::string& script, const std::size_t position)
{
	return position < script.size() && script[position] == '=' && (position + 1 >= script.size() || script[position + 1] != '=');
}

// @name = value is a definition. @[...] never is, and @name == value is a comparison.
[[nodiscard]] std::optional<Definition> findDefinition(const std::string& script, const std::size_t position)
{
	if (position + 1 >= script.size() || script[position + 1] == '[')
		return std::nullopt;

	const auto nameEnd = skipName(script, position + 1);
	const auto afterName = skipSpaces(script, nameEnd);
	if (!isAssignment(script, afterName))
		return std::nullopt;

	auto valueStart = afterName + 1;
	while (valueStart < script.size() && isSpace(script[valueStart]) && script[valueStart] != '\n')
		++valueStart;
	return Definition{script.substr(position + 1, nameEnd - position - 1), valueStart};
}

// Files the variable a definition defines, and tells us where the script goes on. A broken definition is dropped, line and all.
[[nodiscard]] std::size_t readDefinition(const std::string& script,
	 const Definition& definition,
	 std::map<std::string, double>& variables,
	 const std::string& source)
{
	auto valueStart = definition.valueStart;
	try
	{
		if (valueStart < script.size() && script[valueStart] == '@')
		{
			variables[definition.name] = readValue(script, valueStart, variables);
			return valueStart;
		}
		auto valueEnd = valueStart;
		while (valueEnd < script.size() && !isSpace(script[valueEnd]) && script[valueEnd] != '}' && script[valueEnd] != '#')
			++valueEnd;
		variables[definition.name] = std::stod(script.substr(valueStart, valueEnd - valueStart));
		return valueEnd;
	}
	catch (const std::exception& e)
	{
		Log(LogLevel::Warning) << "Script variable @" << definition.name << " in " << source << " is broken (" << e.what() << "). Dropping it.";
		const auto end = script.find('\n', valueStart);
		return end == std::string::npos ? script.size() : end;
	}
}

// What to write in place of the @name or @[ math ] starting here. Moves past it.
[[nodiscard]] std::string resolveUse(const std::string& script,
	 std::size_t& position,
	 const std::map<std::string, double>& variables,
	 const std::string& source)
{
	try
	{
		return formatNumber(readValue(script, position, variables));
	}
	catch (const std::exception& e)
	{
		// Whatever it was, a zero won't trip the parser downstream.
		Log(LogLevel::Warning) << "Script variable use in " << source << " is broken (" << e.what() << "). Substituting 0.";
		while (position < script.size() && !isSpace(script[position]) && script[position] != '}')
			++position;
		return "0";
	}
}
} // namespace

std::string EU5::resolveScriptedVariables(const std::string& script, const std::string& source)
{
	std::map<std::string, double> variables;
	std::string resolved;
	resolved.reserve(script.size());

	std::size_t position = 0;
	while (position < script.size())
	{
		const auto character = script[position];
		if (character == '"' || character == '#')
		{
			// Quoted strings and comments go through untouched.
			const auto end = findVerbatimEnd(script, position);
			resolved += script.substr(position, end - position);
			position = end;
		}
		else if (character != '@')
		{
			resolved += character;
			++position;
		}
		else if (const auto& definition = findDefinition(script, position); definition)
		{
			position = readDefinition(script, *definition, variables, source);
		}
		else
		{
			resolved += resolveUse(script, position, variables, source);
		}
	}

	return resolved;
}
