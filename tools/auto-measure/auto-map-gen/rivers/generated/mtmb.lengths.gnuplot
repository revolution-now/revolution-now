#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.745700"
"5","4.792500"
"6","1.808800"
"7","1.458400"
"8","1.004400"
"9","0.595700"
"10","0.380600"
"11","0.269500"
"12","0.167400"
"13","0.121500"
"14","0.079900"
"15","0.047900"
"16","0.038600"
"17","0.028600"
"18","0.019400"
"19","0.015300"
"20","0.009300"
"21","0.006600"
"22","0.004400"
"23","0.003200"
"24","0.002800"
"25","0.002300"
"26","0.001900"
"27","0.001600"
"28","0.000700"
"29","0.001000"
"30","0.000700"
"31","0.000400"
"32","0.000300"
"33","0.000300"
"34","0.000200"
"35","0.000300"
"36","0.000100"
"37","0.000100"
"38","0.000200"
"39","0.000000"
"40","0.000200"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mtmb) [10000]"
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
