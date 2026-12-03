#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","10.009500"
"5","4.497800"
"6","2.067400"
"7","1.548400"
"8","1.097600"
"9","0.695900"
"10","0.472400"
"11","0.336900"
"12","0.239100"
"13","0.163100"
"14","0.114400"
"15","0.081800"
"16","0.064700"
"17","0.045200"
"18","0.032800"
"19","0.027000"
"20","0.016500"
"21","0.015500"
"22","0.007300"
"23","0.006800"
"24","0.005700"
"25","0.003400"
"26","0.003100"
"27","0.002600"
"28","0.001500"
"29","0.001500"
"30","0.001100"
"31","0.000900"
"32","0.000200"
"33","0.000500"
"34","0.000300"
"35","0.000200"
"36","0.000100"
"37","0.000200"
"38","0.000100"
"39","0.000100"
"40","0.000000"
"41","0.000000"
"42","0.000000"
"43","0.000100"
"44","0.000000"
"45","0.000000"
"46","0.000000"
"47","0.000100"
"48","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mmmt) [10000]"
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
