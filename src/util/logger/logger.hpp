#pragma once
// 避免初始化时在工作目录创建默认日志，保留自定义日志。
#define ELPP_NO_DEFAULT_LOG_FILE
#define ELPP_FRESH_LOG_FILE

#include <cstdio>
#include <cstdlib>
#include <deque>
#include <easylogging++.cc>
#include <memory>
#include <sstream>
#include <string>

INITIALIZE_EASYLOGGINGPP

namespace custom_logger {
// logger的种类。
enum class LoggerTyp {
    // 基础配置。
    BASE,
    // 默认输出。
    DEFAULT,
    // 按文件数量滚动。
    ROLLING_NUM,
    // 按时间滚动。
    ROLLING_TIME
};

// 自定义日志记录器基类。
class BaseLogger {
protected:
    using ConfTyp = el::ConfigurationType;
    using Filename = std::string;
    // logger的种类。
    LoggerTyp typ_{LoggerTyp::BASE};
    // 日志的文件的最大大小（如果设置了的话）。
    size_t max_size_{10000000};
    // 保存日志的目录。
    std::string dir_{"../log"};
    // 保存的日志文件名。
    Filename filename_{"log"};

public:
    // 在指定日志文件保存目录dir后初始化日志记录器基类。
    explicit BaseLogger(const Filename& filename, const std::string& dir)
        : dir_(dir), filename_(filename) {}
    // 使用默认日志位置。
    BaseLogger() = default;
    // 允许通过基类指针释放日志器。
    virtual ~BaseLogger() = default;

protected:
    // 由具体策略配置日志输出。
    virtual void initLogger() = 0;
    // 以format的形式返回当前时间。
    static std::string CurrentTime(const char* format = "%Y-%M-%d_%H-%m-%s") {
        auto precision = el::base::SubsecondPrecision(3);
        return el::base::utils::DateTime::getDateTime(format, &precision);
    }
};

using LoggerPtr = std::unique_ptr<BaseLogger>;

// 默认日志记录器。
class DefaultLogger : public BaseLogger {
public:
    // 在指定日志文件名filename和保存目录dir后初始化默认日志记录器。
    explicit DefaultLogger(const Filename& filename, const std::string& dir)
        : BaseLogger(filename, dir) {
        typ_ = LoggerTyp::DEFAULT;
        this->initLogger();
        LOG(INFO) << "Init default logger.";
    }
    // 记录默认日志器退出。
    ~DefaultLogger() override { LOG(INFO) << "Deconstruct default logger."; }

protected:
    // 初始化默认日志记录器。
    void initLogger() override {
        auto default_conf = el::Configurations();
        default_conf.setToDefault();
        default_conf.setGlobally(ConfTyp::Enabled, "true");
        default_conf.setGlobally(ConfTyp::ToFile, "true");
        default_conf.setGlobally(ConfTyp::ToStandardOutput, "true");
        default_conf.setGlobally(ConfTyp::Format,
                                 "[%datetime{%M-%d %H:%m:%s.%g}|%level|%fbase:%line] %msg");
        default_conf.setGlobally(ConfTyp::Filename, dir_ + "/" + filename_ + ".log");
        default_conf.setGlobally(ConfTyp::SubsecondPrecision, "6");
        default_conf.setGlobally(ConfTyp::PerformanceTracking, "true");
        default_conf.setGlobally(ConfTyp::MaxLogFileSize, std::to_string(max_size_));
        default_conf.setGlobally(ConfTyp::LogFlushThreshold, "1");
        el::Loggers::reconfigureAllLoggers(default_conf);
    }
};

// 保存一定数量的日志文件。
class RollingNumLogger : public BaseLogger {
public:
    // 以备份数量上限、文件名和目录配置滚动日志。
    explicit RollingNumLogger(int max_num_files, const std::string& filename,
                              const std::string& dir)
        : BaseLogger(filename, dir), max_num_files_(max_num_files) {
        typ_ = LoggerTyp::ROLLING_NUM;
        init_time_str_ = this->CurrentTime();
        backup_dir_ = dir_ + "/backup_" + init_time_str_;
        this->initLogger();
        LOG(INFO) << "Init rolling num logger.";
    }
    // 退出时归档备份并注销回调。
    ~RollingNumLogger() override {
        std::stringstream ss;
        ss << "tar -zcvf " << dir_ << "/backup_" << init_time_str_ << ".tar.gz " << backup_dir_
           << " && rm -r " << backup_dir_;
        if (std::system(ss.str().c_str()) != 0) {
            std::fputs("日志归档或移动失败\n", stderr);
        }
        LOG(INFO) << "Deconstruct rolling num logger.";
        el::Helpers::uninstallPreRollOutCallback();
    }

protected:
    // 初始化可以备份一定数量日志文件的logger。
    void initLogger() override {
        el::Loggers::addFlag(el::LoggingFlag::StrictLogFileSizeCheck);
        auto default_conf = el::Configurations();
        default_conf.setToDefault();
        default_conf.setGlobally(ConfTyp::Enabled, "true");
        default_conf.setGlobally(ConfTyp::ToFile, "true");
        default_conf.setGlobally(ConfTyp::ToStandardOutput, "true");
        default_conf.setGlobally(ConfTyp::Format,
                                 "[%datetime{%M-%d %H:%m:%s.%g}|%level|%fbase:%line] %msg");
        default_conf.setGlobally(ConfTyp::Filename, dir_ + "/" + filename_ + ".log");
        default_conf.setGlobally(ConfTyp::SubsecondPrecision, "3");
        default_conf.setGlobally(ConfTyp::PerformanceTracking, "false");
        default_conf.setGlobally(ConfTyp::MaxLogFileSize, std::to_string(max_size_));
        el::Loggers::reconfigureAllLoggers(default_conf);
        auto rollout_handler = [this](const char* filename, std::size_t) {
            if (max_num_files_ <= 0) {
                return;
            }
            // 移动文件filename的目标目录和目标文件名。
            Filename tgt_filename = backup_dir_ + "/backup_" + this->CurrentTime() + ".log";
            std::stringstream ss;
            if (backup_files_.size() < static_cast<size_t>(max_num_files_)) {
                // 未达到上限时直接新增备份。
                ss << "mkdir -p " << backup_dir_ << " && mv " << filename << " " << tgt_filename;
                backup_files_.push_back(tgt_filename);
            } else {
                ss << "rm " << backup_files_.front() << " && mv " << filename << " "
                   << tgt_filename;
                backup_files_.pop_front();
                backup_files_.push_back(tgt_filename);
            }
            if (std::system(ss.str().c_str()) != 0) {
                std::fputs("日志归档或移动失败\n", stderr);
            }
        };
        el::Helpers::installPreRollOutCallback(rollout_handler);
    }

protected:
    // 最多备份多少份日志。
    int max_num_files_;
    // logger初始化的时间。
    std::string init_time_str_;
    // 保存备份文件的目录。
    std::string backup_dir_;
    // 现在备份的若干份文件的文件名。
    std::deque<Filename> backup_files_;
};
}

// 输入日志文件名filename和保存目录dir初始化默认日志记录器。
auto createDefaultLogger(const std::string& filename = "log", const std::string& dir = "../log") {
    return std::make_unique<custom_logger::DefaultLogger>(filename, dir);
}

// 按指定数量、文件名及目录创建滚动日志器。
auto createRollingNumLogger(int max_num_files, const std::string& filename = "log",
                            const std::string& dir = "../log") {
    return std::make_unique<custom_logger::RollingNumLogger>(max_num_files, filename, dir);
}
