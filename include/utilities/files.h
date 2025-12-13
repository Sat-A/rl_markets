#ifndef FILES_H
#define FILES_H

#include <glob.h>
#include <string>
#include <vector>
#include <iostream>
#include <sys/stat.h>

using std::string;
using std::vector;

inline vector<string> glob(const string& pat)
{
    using namespace std;

    glob_t glob_result;
    glob(pat.c_str(), GLOB_TILDE, NULL, &glob_result);

    vector<string> paths;
    for (unsigned int i = 0; i < glob_result.gl_pathc; ++i)
        paths.push_back(string(glob_result.gl_pathv[i]));

    globfree(&glob_result);

    return paths;
}

inline bool check_exists(string path)
{
    struct stat info;

    if (stat(path.c_str(), &info) != 0)
        return false;
    else
        return true;
}

vector<std::tuple<string, string, string>> get_file_sample(
    string md_dir,
    string tas_dir,
    vector<string> symbols) {

    vector<std::tuple<string, string, string>> all_files;
    for (auto s : symbols) {
        // Try symbol subdirectory first (standard format)
        string md_s_dir(md_dir + "/" + s);
        string tas_s_dir(tas_dir + "/" + s);

        bool use_subdirs = check_exists(md_s_dir) && check_exists(tas_s_dir);
        
        if (!use_subdirs) {
            // Fall back to LOBSTER format: files directly in md_dir with symbol prefix
            // Extract symbol name without venue (e.g., "AMZN" from "AMZN.L")
            size_t dot_pos = s.find('.');
            string symbol_prefix = (dot_pos != string::npos) ? s.substr(0, dot_pos) : s;
            
            // Check if LOBSTER files exist directly in md_dir
            auto lobster_files = glob(md_dir + "/" + symbol_prefix + "*_message_*.csv");
            if (lobster_files.empty()) {
                throw runtime_error("No such directory: " + md_s_dir + " and no LOBSTER files in " + md_dir);
            }
            
            // Process LOBSTER files (message_* -> orderbook_*)
            for (auto f : lobster_files) {
                // Convert message file path to orderbook file path
                string tf = f;
                size_t msg_pos = tf.find("_message_");
                if (msg_pos != string::npos) {
                    tf.replace(msg_pos, 9, "_orderbook_");  // Replace "_message_" with "_orderbook_"
                    
                    if (access(tf.c_str(), F_OK) != -1) {
                        all_files.push_back(std::make_tuple(s, f, tf));
                    }
                }
            }
        } else {
            // Standard subdirectory format
            if (not check_exists(md_s_dir))
                throw runtime_error("No such directory: " + md_s_dir);

            if (not check_exists(tas_s_dir))
                throw runtime_error("No such directory: " + tas_s_dir);

            // Find all file paths:
            auto files = glob(md_s_dir + "/*.csv");

            for (auto f : files) {
                string tf = f;

                tf.replace(0, md_dir.size(), tas_dir);

                int loc = f.find("md_");
                if (loc != -1)
                    tf.replace(loc+1, 2, "tas");
                else
                    throw runtime_error("Unexpected file name: " + f);

                if (access(tf.c_str(), F_OK) != -1)
                    all_files.push_back(std::make_tuple(s, f, tf));
            }
        }
    }

    return all_files;
}

vector<std::tuple<string, string, string>> get_sample_window(
    string md_dir, string tas_dir, string symbol, vector<string> search_patterns) {

    vector<std::tuple<string, string, string>> samples;

    string md_s_dir(md_dir + "/" + symbol);
    string tas_s_dir(tas_dir + "/" + symbol);

    if (not check_exists(md_s_dir))
        throw runtime_error("No such directory: " + md_s_dir);

    if (not check_exists(tas_s_dir))
        throw runtime_error("No such directory: " + tas_s_dir);

    // Find all file paths:
    for (auto p : search_patterns) {
        auto md_files = glob(md_s_dir + "/*" + p + "*.csv");
        auto tas_files = glob(tas_s_dir + "/*" + p + "*.csv");

        if (md_files.size() != tas_files.size())
            throw runtime_error("No matching files for MD and TAS.");
        else
            samples.push_back(std::make_tuple(symbol, md_files[0], tas_files[0]));
    }

    return samples;
}

#endif
