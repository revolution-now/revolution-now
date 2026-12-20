#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.683600"
"5","4.735900"
"6","1.802500"
"7","1.427300"
"8","0.977900"
"9","0.573900"
"10","0.360500"
"11","0.248400"
"12","0.162100"
"13","0.112000"
"14","0.070500"
"15","0.044600"
"16","0.038100"
"17","0.024700"
"18","0.019500"
"19","0.011700"
"20","0.009500"
"21","0.005400"
"22","0.003300"
"23","0.003100"
"24","0.002500"
"25","0.001900"
"26","0.000700"
"27","0.000800"
"28","0.000900"
"29","0.000300"
"30","0.000400"
"31","0.000100"
"32","0.000000"
"33","0.000000"
"34","0.000400"
"35","0.000200"
"36","0.000100"
"37","0.000100"
"38","0.000000"
"39","0.000000"
"40","0.000000"
"41","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mtmm) [10000]"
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
