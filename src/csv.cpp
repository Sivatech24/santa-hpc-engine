#include "santa/csv.hpp"
#include <fstream>
#include <stdexcept>

namespace santa {
static std::vector<std::string> parse_line(const std::string& line) {
    std::vector<std::string> out;
    std::string cell;
    bool quoted = false;
    for (std::size_t i=0; i<line.size(); ++i) {
        char c=line[i];
        if (quoted) {
            if (c=='"' && i+1<line.size() && line[i+1]=='"') { cell+='"'; ++i; }
            else if (c=='"') quoted=false;
            else cell+=c;
        } else {
            if (c=='"') quoted=true;
            else if (c==',') { out.push_back(cell); cell.clear(); }
            else if (c!='\r') cell+=c;
        }
    }
    out.push_back(cell);
    return out;
}
CsvTable read_csv(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open CSV: "+path);
    std::string line;
    CsvTable t;
    if (!std::getline(f,line)) return t;
    t.headers=parse_line(line);
    while (std::getline(f,line)) {
        auto vals=parse_line(line);
        CsvRow row;
        for (std::size_t i=0;i<t.headers.size();++i)
            row[t.headers[i]]=i<vals.size()?vals[i]:"";
        t.rows.push_back(std::move(row));
    }
    return t;
}
std::string csv_escape(const std::string& s) {
    if (s.find_first_of(",\"\r\n")==std::string::npos) return s;
    std::string o="\"";
    for(char c:s) { if(c=='"') o+="\"\""; else o+=c; }
    return o+"\"";
}
void write_csv(const std::string& path,const std::vector<std::string>& h,
               const std::vector<std::vector<std::string>>& rows) {
    std::ofstream f(path);
    if(!f) throw std::runtime_error("Cannot write CSV: "+path);
    for(std::size_t i=0;i<h.size();++i) f<<(i?",":"")<<csv_escape(h[i]);
    f<<"\n";
    for(const auto& r:rows) {
        for(std::size_t i=0;i<h.size();++i)
            f<<(i?",":"")<<csv_escape(i<r.size()?r[i]:"");
        f<<"\n";
    }
}
}
