# -*- coding: utf-8 -*-
import copy

from utils.path import Path


class PathLoader:
    def __init__(self):
        self.paths = []

    def getPaths(self):
        return copy.deepcopy(self.paths)

    def loadPathFromFile(self, filename):
        file = open(filename, "r")
        for line_ in file.readlines():
            line = line_.strip()
            if not "Path info" in line:
                continue
            path = Path()
            path.setCost(round(float(self.getCostStr(line)), 2))
            line = line.split("details = ")[-1].split("-->")
            for path_point_str in line:
                x_str = self.getXStr(path_point_str)
                y_str = self.getYStr(path_point_str)
                if x_str == None or y_str == None:
                    continue
                else:
                    [x, y] = [round(float(x_str), 2), round(float(y_str), 2)]
                    path.addPathPoint(x, y)
            if path.getSize() > 0:
                self.paths.append(path)

    def getXStr(self, path_point_str):
        start_index = path_point_str.find("x")
        if start_index == -1:
            return None
        end_index = path_point_str.find(",", start_index)
        return path_point_str[start_index + 2 : end_index]

    def getYStr(self, path_point_str):
        start_index = path_point_str.find("y")
        if start_index == -1:
            return None
        end_index = path_point_str.find("]", start_index)
        return path_point_str[start_index + 2 : end_index]

    def getCostStr(self, line):
        start_index = line.find("cost = ")
        if start_index == -1:
            return None
        end_index = line.find(",", start_index)
        return line[start_index + 7 : end_index]
