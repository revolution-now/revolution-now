#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","7.914000"
"5","3.449900"
"6","1.541600"
"7","1.249400"
"8","0.871700"
"9","0.571000"
"10","0.388200"
"11","0.264200"
"12","0.194800"
"13","0.133500"
"14","0.097500"
"15","0.068500"
"16","0.055000"
"17","0.038300"
"18","0.026000"
"19","0.017400"
"20","0.013800"
"21","0.010900"
"22","0.008400"
"23","0.004400"
"24","0.004200"
"25","0.003200"
"26","0.002700"
"27","0.001300"
"28","0.001300"
"29","0.001400"
"30","0.001300"
"31","0.000300"
"32","0.000500"
"33","0.000300"
"34","0.000200"
"35","0.000100"
"36","0.000100"
"37","0.000200"
"38","0.000200"
"39","0.000000"
"40","0.000100"
"41","0.000100"
"42","0.000000"
"43","0.000000"
"44","0.000000"
"45","0.000000"
"46","0.000000"
"47","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (tmmm) [10000]"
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
