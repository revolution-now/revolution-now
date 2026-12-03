#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","10.032400"
"5","3.512000"
"6","1.283900"
"7","1.060600"
"8","0.720000"
"9","0.418200"
"10","0.252200"
"11","0.169900"
"12","0.108300"
"13","0.076200"
"14","0.049200"
"15","0.031200"
"16","0.023300"
"17","0.015500"
"18","0.009900"
"19","0.007000"
"20","0.005700"
"21","0.003700"
"22","0.001700"
"23","0.001600"
"24","0.000700"
"25","0.001200"
"26","0.000700"
"27","0.000300"
"28","0.000200"
"29","0.000200"
"30","0.000100"
"31","0.000000"
"32","0.000000"
"33","0.000200"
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
