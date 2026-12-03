#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","11.735200"
"5","5.041100"
"6","2.235800"
"7","1.842800"
"8","1.315300"
"9","0.861900"
"10","0.598600"
"11","0.416400"
"12","0.301900"
"13","0.212600"
"14","0.157800"
"15","0.117200"
"16","0.086100"
"17","0.063300"
"18","0.051000"
"19","0.034700"
"20","0.028000"
"21","0.022100"
"22","0.014500"
"23","0.012100"
"24","0.009100"
"25","0.008100"
"26","0.005400"
"27","0.003500"
"28","0.002300"
"29","0.002100"
"30","0.002000"
"31","0.001100"
"32","0.000700"
"33","0.001500"
"34","0.000800"
"35","0.000600"
"36","0.000800"
"37","0.000700"
"38","0.000300"
"39","0.000200"
"40","0.000200"
"41","0.000300"
"42","0.000100"
"43","0.000100"
"44","0.000000"
"45","0.000300"
"46","0.000100"
"47","0.000000"
"48","0.000000"
"49","0.000100"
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
