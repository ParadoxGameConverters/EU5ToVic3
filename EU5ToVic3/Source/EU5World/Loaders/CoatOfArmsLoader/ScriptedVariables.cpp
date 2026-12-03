#include "ScriptedVariables.h"
#include "Log.h"
#include <cctype>
#include <map>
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
		{
			++position;
			const auto result = sum();
			skipWhitespace();
			if (position >= expression.size() || expression[position] != ')')
				throw std::runtime_error("missing )");
			++position;
			return result;
		}
		if (std::isdigit(static_cast<unsigned char>(expression[position])) || expression[position] == '.')
		{
			std::size_t length = 0;
			const auto result = std::stod(expression.substr(position), &length);
			position += length;
			return result;
		}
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
} // namespace

std::string EU5::resolveScriptedVariables(const std::string& script)
{
	std::map<std::string, double> variables;
	std::string resolved;
	resolved.reserve(script.size());

	std::size_t position = 0;
	while (position < script.size())
	{
		const auto character = script[position];

		// Quoted strings and comments go through untouched.
		if (character == '"' || character == '#')
		{
			const auto end = character == '"' ? script.find('"', position + 1) : script.find('\n', position);
			const auto stop = end == std::string::npos ? script.size() : (character == '"' ? end + 1 : end);
			resolved += script.substr(position, stop - position);
			position = stop;
			continue;
		}
		if (character != '@')
		{
			resolved += character;
			++position;
			continue;
		}

		// @name = value is a definition. @[...] never is.
		if (position + 1 < script.size() && script[position + 1] != '[')
		{
			auto nameEnd = position + 1;
			while (nameEnd < script.size() && isNameCharacter(script[nameEnd]))
				++nameEnd;
			auto afterName = nameEnd;
			while (afterName < script.size() && isSpace(script[afterName]))
				++afterName;
			if (afterName < script.size() && script[afterName] == '=' && (afterName + 1 >= script.size() || script[afterName + 1] != '='))
			{
				const auto name = script.substr(position + 1, nameEnd - position - 1);
				auto valueStart = afterName + 1;
				while (valueStart < script.size() && isSpace(script[valueStart]) && script[valueStart] != '\n')
					++valueStart;
				try
				{
					if (valueStart < script.size() && script[valueStart] == '@')
					{
						variables[name] = readValue(script, valueStart, variables);
						position = valueStart;
					}
					else
					{
						auto valueEnd = valueStart;
						while (valueEnd < script.size() && !isSpace(script[valueEnd]) && script[valueEnd] != '}' && script[valueEnd] != '#')
							++valueEnd;
						variables[name] = std::stod(script.substr(valueStart, valueEnd - valueStart));
						position = valueEnd;
					}
				}
				catch (const std::exception& e)
				{
					Log(LogLevel::Warning) << "Script variable @" << name << " is broken (" << e.what() << "). Dropping it.";
					const auto end = script.find('\n', valueStart);
					position = end == std::string::npos ? script.size() : end;
				}
				continue;
			}
		}

		// Everything else is a use.
		try
		{
			resolved += formatNumber(readValue(script, position, variables));
		}
		catch (const std::exception& e)
		{
			// Whatever it was, a zero won't trip the parser downstream.
			Log(LogLevel::Warning) << "Script variable use is broken (" << e.what() << "). Substituting 0.";
			while (position < script.size() && !isSpace(script[position]) && script[position] != '}')
				++position;
			resolved += "0";
		}
	}

	return resolved;
}
