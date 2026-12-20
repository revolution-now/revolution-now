#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","10.008600"
"5","3.511800"
"6","1.278000"
"7","1.068700"
"8","0.709600"
"9","0.409900"
"10","0.256600"
"11","0.169600"
"12","0.106100"
"13","0.073200"
"14","0.050300"
"15","0.031200"
"16","0.019100"
"17","0.013500"
"18","0.010200"
"19","0.006800"
"20","0.003400"
"21","0.003700"
"22","0.002100"
"23","0.001000"
"24","0.001200"
"25","0.000600"
"26","0.000600"
"27","0.000100"
"28","0.000200"
"29","0.000200"
"30","0.000100"
"31","0.000400"
"32","0.000100"
"33","0.000000"
"34","0.000000"
"35","0.000000"
"36","0.000000"
"37","0.000000"
"38","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (ttmm) [10000]"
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
