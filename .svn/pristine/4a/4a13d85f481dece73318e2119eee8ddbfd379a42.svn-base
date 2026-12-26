#include "libtrModern/codec.hpp"
#include <array>
namespace trmodern {
namespace {
constexpr std::array<std::pair<std::string_view, Rpc>, 14> kRpcs{{
    {"InformResponse", Rpc::InformResponse}, {"Inform", Rpc::Inform},
    {"GetParameterValuesResponse", Rpc::GetParameterValuesResponse},
    {"GetParameterValues", Rpc::GetParameterValues},
    {"SetParameterValuesResponse", Rpc::SetParameterValuesResponse},
    {"SetParameterValues", Rpc::SetParameterValues},
    {"GetParameterNames", Rpc::GetParameterNames},
    {"FactoryReset", Rpc::FactoryReset},
    {"TransferComplete", Rpc::TransferComplete},
    {"GetRPCMethods", Rpc::GetRpcMethods},
    {"Download", Rpc::Download}, {"Upload", Rpc::Upload},
    {"Reboot", Rpc::Reboot}, {"Fault", Rpc::Fault},
}};
} // namespace
std::expected<Message, int> parse(std::span<const char> xml) {
    if (xml.empty()) return std::unexpected(-1);
    std::string_view s(xml.data(), xml.size());
    Message m;
    if (auto p = s.find(":ID>"); p != std::string_view::npos) {
        auto v = s.substr(p + 4);
        if (auto e = v.find('<'); e != std::string_view::npos)
            m.id = std::string(v.substr(0, e));
    }
    for (auto [name, rpc] : kRpcs)
        if (s.find(name) != std::string_view::npos) { m.rpc = rpc; break; }
    if (m.rpc == Rpc::Unknown) return std::unexpected(-1);
    std::string_view rest = s;
    while (true) {
        auto p = rest.find("<string>");
        if (p == std::string_view::npos) break;
        auto v = rest.substr(p + 8);
        auto e = v.find("</string>");
        if (e == std::string_view::npos) break;
        m.names.push_back(v.substr(0, e));
        rest = v.substr(e + 9);
    }
    return m;
}
std::expected<std::string, int> write_inform_response(std::string_view id) {
    std::string out =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "xmlns:cwmp=\"urn:dslforum-org:cwmp-1-0\">"
        "<soap:Header><cwmp:ID soap:mustUnderstand=\"1\">";
    out += id.empty() ? "1" : id;
    out += "</cwmp:ID></soap:Header>"
           "<soap:Body><cwmp:InformResponse><MaxEnvelopes>1</MaxEnvelopes>"
           "</cwmp:InformResponse></soap:Body></soap:Envelope>";
    return out;
}
} // namespace trmodern
