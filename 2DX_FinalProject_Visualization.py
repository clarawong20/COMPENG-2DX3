# Clara Wong - 400372818, wongc148

'''
Adapted from the lecture example code for data visualization
'''

import serial
import numpy as np
import open3d as o3d
import math
import csv
import os

NUMSCANS = 5
NUMPOINTS = 32
X_MOVEMENT = 1000

def calculateYZ(distances):
    '''
    Calculate y and z coordinates, prints to csv to verify 
    '''
    
    # Angles corresponding to the measurements
    if NUMPOINTS == 8:
        angles_degrees = [0, 45, 90, 135, 180, 225, 270, 315]
    elif NUMPOINTS == 32:
        angles_degrees = []
        angle = 0
        for count in range(NUMPOINTS):
            angles_degrees.append(angle)
            angle += 11.25
    elif NUMPOINTS == 64:
        angles_degrees = []
        angle = 0
        for count in range(NUMPOINTS):
            angles_degrees.append(angle)
            angle += 5.625
        

    # Convert angles from degrees to radians
    angles_radians = [math.radians(angle) for angle in angles_degrees]

    # Initialize lists to store z, y coordinates
    z_coordinates = []
    y_coordinates = []

    # Convert polar coordinates to Cartesian coordinates
    for distance, angle in zip(distances, angles_radians):
        z = distance * math.cos(angle)
        y = distance * math.sin(angle)
        z_coordinates.append(z)
        y_coordinates.append(y)

    # Output the coordinates
    for y, z in zip(y_coordinates, z_coordinates):
        print(f"({y:.2f}, {z:.2f})")

    # Write y and z coordinates to a CSV file
    with open('yz_coordinates.csv', 'w', newline='') as csvfile:
        writer = csv.writer(csvfile)
        writer.writerow(['Y', 'Z'])  
        for y, z in zip(y_coordinates, z_coordinates):
            writer.writerow([y, z])

    print("finished - view in csv file")
    return [y_coordinates, z_coordinates]

def writeXYZ(x, y_arr, z_arr):
    '''
    Writes yz slice to .xyz file
    '''

    # check if xyz file exists, if it doesn't create one. if it does, append to the pre-existing file
    if not os.path.exists("deliverable2.xyz"):
        mode = "w"
    else:
        mode = "a"  

    with open("deliverable2.xyz", mode) as f:
        for i in range(len(y_arr)):
            f.write(f"{x*X_MOVEMENT} {y_arr[i]} {z_arr[i]}\n")  
    print("created/updated .xyz file, check it out!")

def visualizePCD():
    '''
    Function that allows visualization of an .xyz file using open3d
    '''
    #Read the test data in from the file we created        
    print("Read in the prism point cloud data (pcd)")
    pcd = o3d.io.read_point_cloud("deliverable2.xyz", format="xyz")

    #Lets see what our point cloud data looks like graphically       
    print("Lets visualize the PCD: (spawns seperate interactive window)")
    o3d.visualization.draw_geometries([pcd])

    #Give each vertex a unique number
    num_vertex = NUMSCANS * NUMPOINTS
    yz_slice_vertex = []
    for x in range(0,num_vertex):
        yz_slice_vertex.append([x])

    #Define coordinates to connect lines in each yz slice        
    lines = []  
    for x in range(0, num_vertex, NUMPOINTS):
        idx = 0
        while idx < (NUMPOINTS-1):
            lines.append([yz_slice_vertex[x+idx], yz_slice_vertex[x+idx+1]])
            idx += 1
        lines.append([yz_slice_vertex[idx], yz_slice_vertex[x]]) # connect final vertex to first vertex of yz slice

    #Define coordinates to connect lines between current and next yz slice        
    for x in range(0,(num_vertex-NUMPOINTS-1),NUMPOINTS):
        idx = 0
        while idx < NUMPOINTS:
            lines.append([yz_slice_vertex[x+idx], yz_slice_vertex[x+idx+NUMPOINTS]]) # 0, 0 + numpoints
            idx += 1


    #This line maps the lines to the 3d coordinate vertices
    line_set = o3d.geometry.LineSet(points=o3d.utility.Vector3dVector(np.asarray(pcd.points)),lines=o3d.utility.Vector2iVector(lines))

    #Lets see what our point cloud data with lines looks like graphically       
    o3d.visualization.draw_geometries([line_set])


if __name__ == "__main__":
    s = serial.Serial('COM5', 115200, timeout=10)

    print("Opening: " + s.name)

    # reset the buffers of the UART port to delete the remaining data in the buffers
    s.reset_output_buffer()
    s.reset_input_buffer()

    scanData = np.zeros((NUMSCANS,NUMPOINTS))

    # wait for user's signal to start the program
    input("Press Enter to scan...")
    # send the character 's' to MCU via UART
    # This will signal MCU to start the transmission
    s.write('s'.encode())

    for i in range(NUMSCANS):
        j = 0
        while j < NUMPOINTS:
            x = s.readline()
            if x.decode().strip().isdigit():
                scan = float(x.decode().strip())
                scanData[i][j] = scan
                print("scan data[", i,"][", j,"] is ", scanData[i][j])
                j += 1
        
        yz_coordinates = calculateYZ(scanData[i])
        y_coordinates = yz_coordinates[0]
        z_coordinates = yz_coordinates[1]

        writeXYZ(i, y_coordinates, z_coordinates)
    
    visualizePCD()

    #close the port
    print("Closing: " + s.name)
    s.close()
