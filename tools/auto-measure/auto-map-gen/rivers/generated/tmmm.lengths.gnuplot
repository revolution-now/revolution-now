#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","7.873100"
"5","3.445700"
"6","1.568000"
"7","1.231700"
"8","0.868400"
"9","0.575400"
"10","0.396400"
"11","0.276600"
"12","0.197500"
"13","0.130500"
"14","0.097900"
"15","0.071700"
"16","0.052000"
"17","0.040800"
"18","0.026800"
"19","0.018800"
"20","0.012300"
"21","0.011500"
"22","0.008100"
"23","0.005400"
"24","0.004300"
"25","0.002500"
"26","0.002600"
"27","0.002200"
"28","0.001400"
"29","0.001300"
"30","0.000700"
"31","0.000600"
"32","0.000300"
"33","0.000600"
"34","0.000300"
"35","0.000300"
"36","0.000100"
"37","0.000100"
"38","0.000000"
"39","0.000000"
"40","0.000100"
"41","0.000000"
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
