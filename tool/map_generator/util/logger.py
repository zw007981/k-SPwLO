# -*- coding: utf-8 -*-

import logging
import os


class Logger(object):
    default_format = '%(asctime)s-%(filename)s[line:%(lineno)d]-%(levelname)s: %(message)s'

    def __init__(self, filename, name=__name__, level=logging.INFO, format=default_format):
        self.__name = name
        self.logger = logging.getLogger(self.__name)
        format_str = logging.Formatter(format)
        self.logger.setLevel(level)
        # 将日志打印到控制台。
        stream_handler = logging.StreamHandler()
        stream_handler.setLevel(level)
        stream_handler.setFormatter(format_str)
        # 将日志打印到文件。
        log_path = "./log"
        log_name = log_path + "/" + filename
        if os.path.exists(log_path) is False:
            os.makedirs(log_path)
        file_handler = logging.FileHandler(log_name, mode='w', encoding='utf-8')
        file_handler.setLevel(level)
        file_handler.setFormatter(format_str)
        if not self.logger.handlers:
            self.logger.addHandler(stream_handler)
            self.logger.addHandler(file_handler)
        stream_handler.close()
        file_handler.close()

    @property
    def get_log(self):
        return self.logger


logger = Logger('map_generator.log', name=__name__, level=logging.DEBUG).get_log
