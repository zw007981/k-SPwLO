# -*- coding: utf-8 -*-
import networkx as nx
import random
import sys
from matplotlib import pyplot as plt
from utils.constants import SIZE_X, SIZE_Y, DISRUPTION_RATIO
from utils.logger import logger


class MapGenerator:
    def __init__(self):
        self.checkParameters()
        self.graph = nx.grid_2d_graph(SIZE_X, SIZE_Y)
        self.selectSeveralNodesToDisrupt()
        largest_connected_component = max(nx.connected_components(self.graph), key=len)
        self.graph = self.graph.subgraph(largest_connected_component)
        self.resetNodeAttributes()
        self.printMapInfo()

    # 检查用于生成地图的参数是否合法。
    def checkParameters(self):
        if SIZE_X < 1:
            logger.error("SIZE_X %d is invalid!!!" % (SIZE_X))
            sys.exit(1)
        if SIZE_Y < 1:
            logger.error("SIZE_Y %d is invalid!!!" % (SIZE_Y))
            sys.exit(1)
        if DISRUPTION_RATIO < -0.001 or DISRUPTION_RATIO > 0.999:
            logger.error("DISRUPTION_RATIO %.3f is invalid!!!" % (DISRUPTION_RATIO))
            sys.exit(1)

    # 重置地图中节点的位置和标签。
    def resetNodeAttributes(self):
        self.node_to_pos = dict((n, n) for n in self.graph.nodes())
        self.node_to_label = dict()
        label = 0
        for n in self.graph.nodes():
            self.node_to_label[n] = label
            label += 1

    # 根据DISRUPTION_RATIO随机抹去某些点。
    def selectSeveralNodesToDisrupt(self):
        self.resetNodeAttributes()
        labels_to_disrupt = random.sample(
            list(range(SIZE_X * SIZE_Y - 1)), int(DISRUPTION_RATIO * SIZE_X * SIZE_Y)
        )
        self.nodes_to_disrupt = []
        for [node, label] in self.node_to_label.items():
            if label in labels_to_disrupt:
                self.nodes_to_disrupt.append(node)
        self.graph.remove_nodes_from(self.nodes_to_disrupt)
        self.resetNodeAttributes()

    # 打印地图信息。
    def printMapInfo(self):
        logger.info(
            "In the map generated, the number of nodes is %d, the number of edges is %d."
            % (len(self.node_to_label), self.graph.size())
        )

    # 生成地图文件并保存到本地。
    def generateMapFile(self, map_file_path="map.txt"):
        try:
            f = open(map_file_path, "w")
            f.write(
                "#src_node_x,src_node_y:dst_node1_x,dst_node1_y;dst_node2_x,dst_node2_y...\n"
            )
            f.write(
                "#Num of nodes: %d, num of edges: %d."
                % (len(self.node_to_label), self.graph.size())
            )
            for src_node in self.graph.nodes(data=False):
                f.write("\n")
                src_node_pos = self.node_to_pos[src_node]
                str_to_write = "%d,%d:" % (src_node_pos[0], src_node_pos[1])
                for out_edge in self.graph.edges(src_node):
                    dst_node_pos = self.node_to_pos[out_edge[1]]
                    str_to_write += "%d,%d;" % (dst_node_pos[0], dst_node_pos[1])
                if str_to_write[-1] == ";":
                    str_to_write = str_to_write[:-1]
                f.write(str_to_write)
            f.close()
            logger.info("Map data saved in %s." % map_file_path)
        except:
            logger.error("Unable to open %s!!!" % map_file_path)
            sys.exit(1)

    # 绘制地图。
    def drawMap(self, map_img_path=""):
        fig, ax = plt.subplots(figsize=(20, int(20.0 * SIZE_Y/ SIZE_X)))
        nx.draw_networkx(
            self.graph,
            pos=self.node_to_pos,
            labels=self.node_to_label,
            with_labels=True,
            node_size=500,
            node_color="red",
        )
        plt.axis("scaled")
        plt.axis("on")
        ax.tick_params(left=True, bottom=True, labelleft=True, labelbottom=True)
        plt.xticks(list(range(SIZE_X)))
        plt.yticks(list(range(SIZE_Y)))
        plt.title("Map Image")
        if map_img_path == "":
            plt.show()
        else:
            plt.savefig(map_img_path, dpi=233)
            plt.close()
            logger.info("Map image saved in %s." % map_img_path)
