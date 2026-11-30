#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","10.010500"
"5","3.525500"
"6","1.266500"
"7","1.066900"
"8","0.703300"
"9","0.400100"
"10","0.250500"
"11","0.168400"
"12","0.119800"
"13","0.074100"
"14","0.051900"
"15","0.033100"
"16","0.023800"
"17","0.015500"
"18","0.010300"
"19","0.006100"
"20","0.004800"
"21","0.003500"
"22","0.001900"
"23","0.002200"
"24","0.000900"
"25","0.000400"
"26","0.000300"
"27","0.000700"
"28","0.000300"
"29","0.000200"
"30","0.000000"
"31","0.000100"
"32","0.000100"
"33","0.000000"
"34","0.000100"
"35","0.000100"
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
