#include "Logging.h"
#include <unordered_map>

static std::string DIR_PATH;
static std::string NAME_STR;
static std::size_t DIR_MAX_SIZE;
constexpr std::size_t MB_BYTES = 1024 * 1024;

void logging::LoggingSetup(LogSetting log_setting)
{
    DIR_PATH = log_setting.dir_path;
    NAME_STR = log_setting.name_str;
    DIR_MAX_SIZE = log_setting.dir_max_size * MB_BYTES;

    // Nice Log stuff like clock information
    boost::log::v2_mt_posix::add_common_attributes();

    //    core_ptr log_core = boost::log::core::get();
    //    log_core->set_logging_enabled(false);

    // Set up printing to console
    logging::SetUpConsoleLog(log_setting.console_filter_lvl);

    // Global Log Sink File
    logging::SetUpLogSinks();

    // Global Filter
    boost::log::v2_mt_posix::core::get()->set_filter(
        boost::log::v2_mt_posix::trivial::severity >= log_setting.global_filter_lvl);
    LOG(log_setting.global_filter_lvl) << "Global Filter Level";
}

void logging::SetUpConsoleLog(logging::severity_level sev_lvl)
{
    auto console_sink = logging::add_console_log(std::cout);
    console_sink->set_formatter(&logging::ColoringFormatter);

    // Color demonstration
    LOG(logging::trace) << "Color demonstration:";
    LOG(logging::trace) << "trace";
    LOG(logging::debug) << "debug";
    LOG(logging::info) << "info";
    LOG(logging::warning) << "warning";
    LOG(logging::error) << "error";
    LOG(logging::fatal) << "fatal";

    // Set the filter after the demo
    console_sink->set_filter(logging::severity >= sev_lvl);
}

void logging::SetUpLogSinks()
{
    //    SetupSevLvlEQSink(logging::trace);
    SetupSevLvlGTSink(logging::debug);
    SetupSevLvlGTSink(logging::info);
}

void logging::SetupSevLvlEQSink(logging::severity_level sev_lvl)
{
    std::string log_file_pattern = NAME_STR
        + "_" + SevToStr(sev_lvl)
        + "_%Y-%m-%d_%H-%M-%S.log";

    time_t rawtime;
    struct tm timeinfo {
    };
    char buffer[80];

    time(&rawtime);
    localtime_r(&rawtime, &timeinfo);

    std::strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &timeinfo);
    std::string channel_str = NAME_STR + std::string(buffer);

    logging::add_file_log(
        logging::keywords::file_name = DIR_PATH + "/" + log_file_pattern,
        logging::keywords::filter = (severity == sev_lvl),
        //logging::keywords::format = "[%TimeStamp%]: %Message%",

        logging::keywords::rotation_size = 10 * MB_BYTES,
        logging::keywords::target = DIR_PATH,
        logging::keywords::max_size = DIR_MAX_SIZE,
        logging::keywords::scan_method = logging::sinks::file::scan_all,
        //logging::keywords::time_based_rotation = logging::midnight_rotation,
        logging::keywords::auto_flush = true,

        logging::keywords::format = (logging::expr::stream
            << logging::expr::format_date_time<boost::posix_time::ptime>("TimeStamp", "%Y-%m-%d %H:%M:%S.%f")
            // "%Y-%m-%d" not needed?
            << " : <" << logging::severity
            << "> " << logging::expr::smessage
            << std::endl));
}

void logging::SetupSevLvlGTSink(logging::severity_level sev_lvl)
{
    std::string log_file_pattern = NAME_STR
        + "_" + SevToStr(sev_lvl)
        + "_%Y-%m-%d_%H-%M-%S.log";

    time_t rawtime;
    struct tm timeinfo {
    };
    char buffer[80];

    time(&rawtime);
    localtime_r(&rawtime, &timeinfo);

    std::strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &timeinfo);
    std::string channel_str = NAME_STR + std::string(buffer);

    logging::add_file_log(
        logging::keywords::file_name = DIR_PATH + "/" + log_file_pattern,
        logging::keywords::filter = (severity >= sev_lvl),
        //logging::keywords::format = "[%TimeStamp%]: %Message%",

        logging::keywords::rotation_size = 10 * MB_BYTES,
        logging::keywords::target = DIR_PATH,
        logging::keywords::max_size = DIR_MAX_SIZE,
        logging::keywords::scan_method = logging::sinks::file::scan_all,
        //logging::keywords::time_based_rotation = logging::midnight_rotation,
        logging::keywords::auto_flush = true,

        logging::keywords::format = (logging::expr::stream
            << logging::expr::format_date_time<boost::posix_time::ptime>("TimeStamp", "%Y-%m-%d %H:%M:%S.%f")
            // "%Y-%m-%d" not needed?
            << " : <" << logging::severity
            << "> " << logging::expr::smessage));
}

void logging::ColoringFormatter(logging::record_view const& rec, logging::formatting_ostream& strm)
{
    auto _severity = rec[logging::trivial::severity];
    if (_severity) {
        // Set the color
        switch (_severity.get()) {
        case trace:
            break;
        case debug:
            break;
        case logging::info:
            strm << "\033[32m"; // GREEN
            break;
        case logging::warning:
            strm << "\033[33m"; // YELLOW
            break;
        case logging::error:
        case logging::fatal:
            strm << "\033[31m"; // RED
            break;
        }
    }

    // Format the message here...
    strm << rec[logging::expressions::smessage];

    if (_severity) {
        // Restore the default color
        strm << "\033[0m";
    }
}

std::string logging::SevToStr(logging::severity_level sev_lvl)
{
    const static std::unordered_map<logging::severity_level, std::string>
        sev_to_str_map = { { trace, "TRACE" },
            { debug, "DEBUG" },
            { info, "INFO" },
            { warning, "WARNING" },
            { error, "ERROR" },
            { fatal, "FATAL" } };
    return sev_to_str_map.at(sev_lvl);
}