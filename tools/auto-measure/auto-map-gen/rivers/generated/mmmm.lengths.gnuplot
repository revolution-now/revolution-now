#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","11.740600"
"5","5.037600"
"6","2.230900"
"7","1.819200"
"8","1.339300"
"9","0.858900"
"10","0.583800"
"11","0.426300"
"12","0.311100"
"13","0.219400"
"14","0.160000"
"15","0.115200"
"16","0.087500"
"17","0.068700"
"18","0.045900"
"19","0.035000"
"20","0.024200"
"21","0.020300"
"22","0.018900"
"23","0.011400"
"24","0.008600"
"25","0.006600"
"26","0.004600"
"27","0.004600"
"28","0.004000"
"29","0.003300"
"30","0.002500"
"31","0.001200"
"32","0.001300"
"33","0.000600"
"34","0.000500"
"35","0.000800"
"36","0.000600"
"37","0.000500"
"38","0.000200"
"39","0.000300"
"40","0.000300"
"41","0.000400"
"42","0.000200"
"43","0.000300"
"44","0.000000"
"45","0.000000"
"46","0.000000"
"47","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mmmm) [10000]"
set key outside right
set grid
set xlabel "Length"
set ylabel "Count Per Map"
set key autotitle columnhead
set xrange [1:20]
set yrange [0:20]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
