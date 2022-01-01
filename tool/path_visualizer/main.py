# -*- coding: utf-8 -*-
from path_visualizer.path_visualizer import PathVisualizer

if __name__ == "__main__":
    path_visualizer = PathVisualizer()
    path_visualizer.loadPathFromFile("log/k_SPwLO/k_SPwLO_INFO_2021-12-28_16-57-18.log")
    path_visualizer.plot()
