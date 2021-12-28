# -*- coding: utf-8 -*-
from matplotlib import pyplot as plt
from mpl_toolkits.mplot3d import Axes3D
from utils.path_loader import PathLoader
from mpl_toolkits import mplot3d


class PathVisualizer:
    def __init__(self):
        self.path_loader = PathLoader()

    def loadPathFromFile(self, filename):
        self.path_loader.loadPathFromFile(filename)

    def plot(self):
        paths = self.path_loader.getPaths()
        fig = plt.figure(figsize=(7, 7), dpi=123)
        ax = fig.add_subplot(projection="3d")
        for i in range(len(paths)):
            z = 2.0 * i
            list_z = [z for i in range(paths[i].getSize())]
            ax.plot3D(
                paths[i].list_x,
                paths[i].list_y,
                list_z,
                label="Path" + str(i) + ",cost=" + str(paths[i].cost),
            )
            if i == 0:
                ax.scatter(
                    paths[i].list_x[0],
                    paths[i].list_y[0],
                    list_z[0],
                    c="lightgreen",
                    label="Src point",
                )
                ax.scatter(
                    paths[i].list_x[-1],
                    paths[i].list_y[-1],
                    list_z[-1],
                    c="red",
                    label="Dst point",
                )
        ax.set_title("Paths from k-SPwLO")
        ax.set_xlabel("x")
        ax.set_ylabel("y")
        ax.set_zlabel("z")
        ax.legend()
        ax.view_init(90, -90)
        plt.show()
