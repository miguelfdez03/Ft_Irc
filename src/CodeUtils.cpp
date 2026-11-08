#include "CodeUtils.hpp"
#include <string>
#include <vector>

volatile bool	g_running = true;

std::vector<std::string>	parseParams(const std::string &paramStr)
{
	std::vector<std::string> params;
	size_t i = 0;
	size_t len = paramStr.size();

	while (i < len)
	{
		while (i < len && paramStr[i] == ' ')
			++i;
		if (i >= len)
			break ;
		if (paramStr[i] == ':')
		{
			params.push_back(paramStr.substr(i + 1));
			break ;
		}
		size_t start = i;
		while (i < len && paramStr[i] != ' ')
			++i;
		params.push_back(paramStr.substr(start, i - start));
	}
	return params;
}
