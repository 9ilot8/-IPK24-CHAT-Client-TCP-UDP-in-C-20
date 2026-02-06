// Author: Adam Taha
// File: validators/validators.cpp
// description: Implements regex-based validation functions for protocol fields and chat message content.

#include "validators.h"

bool isValidID(const std::string& id) {
    std::regex idPattern("^[A-Za-z0-9-]{1,20}$");
    return std::regex_match(id, idPattern);
}

bool isValidSecret(const std::string& secret) {
    std::regex secretPattern("^[A-Za-z0-9-]{1,128}$");
    return std::regex_match(secret, secretPattern);
}

bool isValidContent(const std::string& content) {
    std::regex contentPattern("^[\\x20-\\x7E]{1,1400}$");
    return std::regex_match(content, contentPattern);
}

bool isValidDName(const std::string& dname) {
    std::regex dnamePattern("^[\\x21-\\x7E]{1,20}$");
    return std::regex_match(dname, dnamePattern);
}
