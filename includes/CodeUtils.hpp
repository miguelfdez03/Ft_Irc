#ifndef CODEUTILS_HPP
# define CODEUTILS_HPP

# include <exception>

// ─── Debug logging ──────────────────────────────────────────────────────── //
# ifdef DEBUG
#  include <iostream>
#  define DEBUG_LOG(msg) std::cerr << "[DEBUG] " << msg << std::endl
# else
#  define DEBUG_LOG(msg)
# endif

// ─── Global running flag (for clean SIGINT shutdown) ────────────────────── //
extern volatile bool	g_running;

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
