#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","5.888500"
"5","3.172000"
"6","1.699100"
"7","1.214300"
"8","0.867200"
"9","0.610800"
"10","0.418100"
"11","0.298900"
"12","0.217600"
"13","0.157800"
"14","0.114700"
"15","0.083000"
"16","0.062700"
"17","0.047600"
"18","0.032400"
"19","0.025900"
"20","0.019200"
"21","0.015900"
"22","0.012800"
"23","0.009100"
"24","0.005900"
"25","0.004800"
"26","0.004500"
"27","0.002400"
"28","0.001800"
"29","0.002100"
"30","0.002000"
"31","0.001000"
"32","0.000700"
"33","0.000500"
"34","0.000300"
"35","0.000800"
"36","0.000200"
"37","0.000200"
"38","0.000100"
"39","0.000200"
"40","0.000000"
"41","0.000100"
"42","0.000000"
"43","0.000000"
"44","0.000100"
"45","0.000200"
"46","0.000000"
"47","0.000300"
"48","0.000100"
"49","0.000000"
"50","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mbmt) [10000]"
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
