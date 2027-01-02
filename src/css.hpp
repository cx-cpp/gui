#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "cx/gui/layout.hpp"
#include "cx/gui/look.hpp"

namespace cx::gui {

using namespace detail;


namespace detail {

class Node;
struct Animation;

struct ExplainedRule {
    std::string selector;
    std::string file;
    int line = 0;
    bool base = false;
    std::vector<std::pair<std::string, std::string>> values;
};

class StyleSheet {
public:
    StyleSheet();
    void parse(const std::string& css);
    void setOrigin(const std::string& file, const std::string& name);
    const std::vector<std::string>& imports() const { return imports_; }
    void apply(Node& root, const std::vector<Node*>& bars, Animation& clock, Node* page = nullptr);
    std::vector<ExplainedRule> explain(const std::vector<const Node*>& path, const Node& target) const;
    void setDark(bool dark) { dark_ = dark; }
    bool usesScheme() const { return uses_scheme_; }
    bool animates() const { return animates_; }
    bool bold() const { return bold_; }
    const std::string& errors() const { return errors_; }

private:
    using Variables = std::map<std::string, std::string>;
    using Setter = std::function<void(Layout&, Look&, bool state)>;

    struct Compound {
        char combinator = 0;
        std::string type;
        std::vector<std::string> names;
        std::vector<std::string> states;
    };

    struct Declaration {
        Setter set;
        std::string name;
        std::string value;
        int line = 0;
        bool important = false;
    };

    struct Rule {
        std::vector<Compound> selector;
        int weight = 0;
        bool state = false;
        bool hint = false;
        bool base = false;
        std::string part;
        std::vector<std::string> part_names;
        std::vector<std::string> part_states;
        std::vector<Declaration> declarations;
        std::string text;
        std::string file;
        int line = 0;
        int scheme = 0;
    };

    void parseRule(const std::string& selectors, const std::string& body, int selector_line, int body_line);
    bool parseSelector(const std::string& text, Rule& rule, std::string& why) const;
    void parseDeclaration(const std::string& text, int line, std::vector<Declaration>& out);
    void error(int line, const std::string& message);
    void parseText(const std::string& css);
    void parseImport(const std::string& text, int line);
    void parseMedia(const std::string& condition, const std::string& body, int line, int body_line);
    void importFile(const std::string& written, int line);
    void applyTo(Node& node, std::vector<const Node*>& path, const Variables& inherited, Animation& clock);
    void applyParts(Node& node, std::vector<const Node*>& path, const Variables& variables, Animation& clock);
    void cascade(const std::vector<const Rule*>& found, Layout& layout, Look& look, const Variables& variables);
    void checkVariables();
    std::string prepareValue(const std::string& text, int line);
    std::vector<const Rule*> matching(const std::vector<const Node*>& path, bool hint = false, const std::string& part = {}, const Node* part_node = nullptr) const;
    Setter setterFor(const Declaration& d, const Variables& variables);
    static bool matches(const Compound& c, const std::vector<const Node*>& path, std::size_t at, bool hint);
    static bool matches(const Rule& rule, const std::vector<const Node*>& path, bool hint);

    std::vector<Rule> rules_;
    std::map<std::string, Setter> resolved_;
    std::vector<Declaration> delayed_;
    bool parsing_base_ = false;
    int scheme_ = 0;
    bool dark_ = false;
    bool uses_scheme_ = false;
    bool animates_ = false;
    bool bold_ = false;
    std::string errors_;
    std::string folder_;
    std::string file_;
    std::string origin_;
    std::string origin_name_;
    std::vector<std::string> chain_;
    std::vector<std::string> chain_names_;
    std::vector<std::string> imports_;
};

}  // namespace detail

}  // namespace cx::gui
