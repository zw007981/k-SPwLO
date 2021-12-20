#pragma once

#include <string>
#include <fstream>
#include <yaml-cpp/yaml.h>
#include <boost/log/support/date_time.hpp>
#include <boost/log/sinks.hpp>
#include <boost/log/utility/setup/formatter_parser.hpp>
#include <boost/log/sources/severity_channel_logger.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup/file.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/log/utility/setup/console.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/attributes/scoped_attribute.hpp>
#include <utility>
#include "LogSetting.h"


namespace logging
{

/********************** Log Directories **********************/
using std::string;

/************** Logging Related Types and Fuctions **************/
// We need to to import the whole namespace
// to get the severity level element names into this namespace
using namespace boost::log::trivial;
using namespace boost::log;
namespace expr = boost::log::expressions;
using str_attr = attributes::constant<std::string>;
using logger = sources::severity_channel_logger<severity_level, std::string>;
using logger_mt = sources::severity_channel_logger_mt<severity_level, std::string>;
using logger_mt_ptr = std::shared_ptr<logger_mt>;

// Global logger
static logger logger_;

BOOST_LOG_ATTRIBUTE_KEYWORD(channel, "Channel", std::string)



// Helper Functions
void LoggingSetup(LogSetting log_setting);

void SetUpConsoleLog(logging::severity_level sev_lvl);

void SetUpLogSinks();

void SetupSevLvlEQSink(logging::severity_level sev_lvl);

void SetupSevLvlGTSink(logging::severity_level sev_lvl);

void ColoringFormatter(logging::record_view const& rec,
                       logging::formatting_ostream& strm);

std::string SevToStr(logging::severity_level sev_lvl);

}

//! This macro is mostly copied from boost::log::trivial
#define LOG(sev_lvl)                                                                 \
    BOOST_LOG_STREAM_WITH_PARAMS(::boost::log::trivial::logger::get(),               \
    (::boost::log::keywords::severity = (sev_lvl)))                                  \
    << (std::string(__FILE__).substr(std::string(__FILE__).rfind('/') + 1) + ":")    \
    << ((std::to_string(__LINE__) + " "))
