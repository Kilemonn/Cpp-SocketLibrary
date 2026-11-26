#pragma once

#include <iostream>

#include "socket_exception.hpp"

namespace kt
{
	class BindingException : public kt::SocketException
	{
		public:
			BindingException(const std::string& s) : kt::SocketException(s) {}
	};
}
