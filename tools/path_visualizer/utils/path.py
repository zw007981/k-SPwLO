# -*- coding: utf-8 -*-


class Path:
    def __init__(self):
        self.list_x = []
        self.list_y = []
        self.cost = 0.0

    def addPathPoint(self, x, y):
        self.list_x.append(x)
        self.list_y.append(y)

    def setCost(self, cost):
        if cost > 0.0:
            self.cost = cost

    def getSize(self):
        return len(self.list_x)
