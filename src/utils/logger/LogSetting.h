#pragma once

#include <boost/log/trivial.hpp>

class LogSetting
{
public:
    LogSetting()
            : dir_path("../log/simulator"), name_str("null"), dir_max_size(1024),
              global_filter_lvl(boost::log::trivial::severity_level::trace),
              console_filter_lvl(boost::log::trivial::severity_level::info)
    {
    
    }
    explicit LogSetting(std::string name_str)
            : dir_path("../log/simulator"), name_str(std::move(name_str)), dir_max_size(1024),
              global_filter_lvl(boost::log::trivial::severity_level::trace),
              console_filter_lvl(boost::log::trivial::severity_level::info)
    {
    
    }
    LogSetting(std::string dir_path, std::string name_str, std::size_t dir_max_size)
            : dir_path(std::move(dir_path)), name_str(std::move(name_str)), dir_max_size(dir_max_size),
              global_filter_lvl(boost::log::trivial::severity_level::trace),
              console_filter_lvl(boost::log::trivial::severity_level::info)
    {
    
    }
    std::string dir_path;
    std::string name_str;
    std::size_t dir_max_size;
    boost::log::trivial::severity_level global_filter_lvl;
    boost::log::trivial::severity_level console_filter_lvl;
};
