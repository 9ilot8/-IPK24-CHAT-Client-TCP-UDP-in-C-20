// Author: Adam Taha
// File: validators/validators.h
// description: Declares input validation helpers for protocol IDs, secrets, display names, and message content.

#ifndef VALIDATORS_H
#define VALIDATORS_H

#include <iostream>
#include <regex>

bool isValidID(const std::string& id);
bool isValidSecret(const std::string& secret);
bool isValidDName(const std::string& dname);
bool isValidContent(const std::string& content);

#endif // VALIDATORS_H
