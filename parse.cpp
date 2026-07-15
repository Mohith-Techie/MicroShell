#include <vector>
#include <string>
#include <sstream>
#include <cstdlib>
#include <cctype>
#include "microshell.h"

using namespace std;

// Fix 4: Environment variable expansion. Replaces $NAME (NAME = alnum/'_')
// with its value from the environment; unknown variables expand to empty.
string expand_env(const string& token) {
    string out;
    for (size_t i = 0; i < token.size(); ++i) {
        if (token[i] == '$' && i + 1 < token.size() &&
            (isalpha((unsigned char)token[i + 1]) || token[i + 1] == '_')) {
            size_t j = i + 1;
            while (j < token.size() &&
                   (isalnum((unsigned char)token[j]) || token[j] == '_'))
                ++j;
            const char* val = getenv(token.substr(i + 1, j - i - 1).c_str());
            if (val) out += val;
            i = j - 1;
        } else {
            out += token[i];
        }
    }
    return out;
}

static vector<string> split(const string& s, char delimiter) {
    vector<string> tokens;
    string token;
    istringstream stream(s);
    while (getline(stream, token, delimiter)) {
        if (!token.empty())
            tokens.push_back(token);
    }
    return tokens;
}

// Strip a single layer of surrounding quotes and expand as appropriate:
//   'literal'  -> kept verbatim, NO env expansion
//   "double"   -> quotes stripped, env expansion applied
//   bare       -> env expansion applied
// NOTE: this is a light pass, not a full tokenizer -- quoted strings that
// contain spaces (e.g. "hello world") are still split by the space-based
// tokenizer below. Upgrading split() to a real quote-aware tokenizer is the
// next step if you need that.
static string process_token(const string& raw) {
    if (raw.size() >= 2 && raw.front() == '\'' && raw.back() == '\'')
        return raw.substr(1, raw.size() - 2);
    if (raw.size() >= 2 && raw.front() == '"' && raw.back() == '"')
        return expand_env(raw.substr(1, raw.size() - 2));
    return expand_env(raw);
}

vector<vector<string>> parse(const string& line) {
    auto piped = split(line, '|');
    vector<vector<string>> result;
    for (auto& cmd : piped) {
        vector<string> processed;
        for (auto& tok : split(cmd, ' '))
            processed.push_back(process_token(tok));
        result.push_back(processed);
    }
    return result;
}