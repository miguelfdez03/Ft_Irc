#ifndef CODEUTILS_HPP
# define CODEUTILS_HPP

# include <exception>
# include <string>
# include <vector>

// ─── Debug logging ──────────────────────────────────────────────────────── //
# ifdef DEBUG
#  include <iostream>
#  define DEBUG_LOG(msg) std::cerr << "[DEBUG] " << msg << std::endl
# else
#  define DEBUG_LOG(msg)
# endif

// ─── Global running flag (for clean SIGINT shutdown) ────────────────────── //
extern volatile bool	g_running;

// ─── Parser de parámetros IRC (respeta el parámetro final ":texto con espacios") ─ //
std::vector<std::string>	parseParams(const std::string &paramStr);

// ─── Exception for disallowed constructors (Orthodox Canonical Form) ────── //
class	invalidConstructorCall : public std::exception
{
	public:
		virtual const char	*what() const throw()
		{
			return ("Invalid constructor call: this operation is not allowed");
		}
};

#endif
