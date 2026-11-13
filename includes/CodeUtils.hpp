#ifndef CODEUTILS_HPP
# define CODEUTILS_HPP

# include <exception>
# include <string>
# include <vector>

# ifdef DEBUG
#  include <iostream>
#  define DEBUG_LOG(msg) std::cerr << "[DEBUG] " << msg << std::endl
# else
#  define DEBUG_LOG(msg)
# endif

extern volatile bool	g_running;

std::vector<std::string>	parseParams(const std::string &paramStr);

class	invalidConstructorCall : public std::exception
{
	public:
		virtual const char	*what() const throw()
		{
			return ("Invalid constructor call: this operation is not allowed");
		}
};

#endif
