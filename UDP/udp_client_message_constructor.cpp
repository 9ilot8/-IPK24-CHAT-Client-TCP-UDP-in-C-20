// Author: Adam Taha
// File: UDP/udp_client_message_constructor.cpp
// description: Builds serialized UDP packet payloads for all supported IPK24-CHAT message types.

#include "udp_client.h"

namespace udpclient {
    std::vector<uint8_t> UdpClient::createConfirmMessage(uint16_t refMessageId) {
        std::vector<uint8_t> msg;
        msg.push_back(static_cast<uint8_t>(MessageType::CONFIRM));
        uint16_t messageIdNetworkOrder = htons(refMessageId);
        msg.insert(msg.end(), (uint8_t*)&messageIdNetworkOrder, (uint8_t*)&messageIdNetworkOrder + sizeof(uint16_t));
        return msg;
    }

    std::vector<uint8_t> UdpClient::createReplyMessage(uint16_t messageId, bool success, uint16_t refMessageId, const std::string& content) {
        std::vector<uint8_t> msg;
        msg.push_back(0x01); // REPLY message type 
        msg.push_back((messageId >> 8) & 0xFF);
        msg.push_back(messageId & 0xFF);
        msg.push_back(success ? 0x01 : 0x00); // result
        msg.push_back((refMessageId >> 8) & 0xFF);
        msg.push_back(refMessageId & 0xFF);
        msg.insert(msg.end(), content.begin(), content.end());
        msg.push_back(0x00); // null terminator
        return msg;
    }

    std::vector<uint8_t> UdpClient::createAuthMessage(uint16_t messageId, const std::string& username, const std::string& displayName, const std::string& secret) {
        std::vector<uint8_t> msg;
        msg.push_back(0x02); // AUTH message type
        msg.push_back((messageId >> 8) & 0xFF);
        msg.push_back(messageId & 0xFF);
        msg.insert(msg.end(), username.begin(), username.end());
        msg.push_back(0x00); // null terminator
        msg.insert(msg.end(), displayName.begin(), displayName.end()); 
        msg.push_back(0x00); // null terminator
        msg.insert(msg.end(), secret.begin(), secret.end());
        msg.push_back(0x00); // null terminator
        return msg;
    }

    std::vector<uint8_t> UdpClient::createJoinMessage(uint16_t messageId, const std::string& channelId, const std::string& displayName) {
        std::vector<uint8_t> msg;
        msg.push_back(0x03); // JOIN message type
        msg.push_back((messageId >> 8) & 0xFF);
        msg.push_back(messageId & 0xFF);
        msg.insert(msg.end(), channelId.begin(), channelId.end());
        msg.push_back(0x00); // null terminator
        msg.insert(msg.end(), displayName.begin(), displayName.end());
        msg.push_back(0x00); // null terminator
        return msg;
    }

    std::vector<uint8_t> UdpClient::createMsgMessage(uint16_t messageId, const std::string& displayName, const std::string& content) {
        std::vector<uint8_t> msg;
        msg.push_back(0x04); // MSG message type
        msg.push_back((messageId >> 8) & 0xFF);
        msg.push_back(messageId & 0xFF);
        msg.insert(msg.end(), displayName.begin(), displayName.end());
        msg.push_back(0x00); // null terminator
        msg.insert(msg.end(), content.begin(), content.end());
        msg.push_back(0x00); // null terminator
        return msg;
    }

    std::vector<uint8_t> UdpClient::createErrMessage(uint16_t messageId, const std::string& displayName, const std::string& content) {
        std::vector<uint8_t> msg;
        msg.push_back(0xFE); // ERR message type
        msg.push_back((messageId >> 8) & 0xFF);
        msg.push_back(messageId & 0xFF);
        msg.insert(msg.end(), displayName.begin(), displayName.end());
        msg.push_back(0x00); // null terminator
        msg.insert(msg.end(), content.begin(), content.end());
        msg.push_back(0x00); // null terminator
        return msg;
    }

    std::vector<uint8_t> UdpClient::createByeMessage(uint16_t messageId) {
        std::vector<uint8_t> msg;
        msg.push_back(0xFF); // BYE message type
        msg.push_back((messageId >> 8) & 0xFF);
        msg.push_back(messageId & 0xFF);
        return msg;
    }
}
