#pragma once
#include <functional>
#include <string>
#include <vector>

#include "cx/gui/layout.hpp"

namespace cx::gui {

class Node;

class StyleSheet {
public:
    void parse(const std::string& css);
    void apply(Node& root) const;
    const std::string& errors() const { return errors_; }

private:
    using Setter = std::function<void(Layout&)>;

    struct Compound {
        char combinator = 0;
        std::string type;
        std::vector<std::string> names;
        std::vector<std::string> states;
    };

    struct Declaration {
        Setter set;
        bool important = false;
    };

    struct Rule {
        std::vector<Compound> selector;
        int weight = 0;
        std::vector<Declaration> declarations;
    };

    void parseRule(const std::string& selectors, const std::string& body, int selector_line, int body_line);
    bool parseSelector(const std::string& text, Rule& rule, std::string& why) const;
    void parseDeclaration(const std::string& text, int line, std::vector<Declaration>& out);
    void error(int line, const std::string& message);
    void applyTo(Node& node, std::vector<const Node*>& path) const;
    static bool matches(const Compound& c, const std::vector<const Node*>& path, std::size_t at);
    static bool matches(const Rule& rule, const std::vector<const Node*>& path);

    std::vector<Rule> rules_;
    std::string errors_;
};

}  // namespace cx::gui
