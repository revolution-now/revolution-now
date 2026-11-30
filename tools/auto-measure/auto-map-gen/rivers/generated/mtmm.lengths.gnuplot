#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.690200"
"5","4.699500"
"6","1.825600"
"7","1.435600"
"8","0.980200"
"9","0.582000"
"10","0.358100"
"11","0.252300"
"12","0.158100"
"13","0.111600"
"14","0.078000"
"15","0.054200"
"16","0.033300"
"17","0.024400"
"18","0.021400"
"19","0.010500"
"20","0.008300"
"21","0.005600"
"22","0.003800"
"23","0.004900"
"24","0.001800"
"25","0.001600"
"26","0.000500"
"27","0.001200"
"28","0.000800"
"29","0.000200"
"30","0.000400"
"31","0.000400"
"32","0.000300"
"33","0.000100"
"34","0.000400"
"35","0.000000"
"36","0.000100"
"37","0.000000"
"38","0.000100"
"39","0.000100"
"40","0.000100"
"41","0.000000"
"42","0.000100"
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
