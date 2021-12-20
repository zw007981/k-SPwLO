# -*- coding: utf-8 -*-
from map_gen.map_gen import MapGenerator

if __name__ == "__main__":
    map_gen = MapGenerator()
    map_gen.generateMapFile("data/map.txt")
    map_gen.drawMap("data/map_img.png")
