#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","10.060100"
"5","4.521700"
"6","2.069400"
"7","1.540200"
"8","1.111300"
"9","0.718000"
"10","0.475000"
"11","0.338400"
"12","0.236200"
"13","0.166900"
"14","0.124700"
"15","0.083900"
"16","0.062500"
"17","0.042300"
"18","0.032900"
"19","0.020500"
"20","0.016500"
"21","0.013500"
"22","0.010400"
"23","0.006800"
"24","0.006000"
"25","0.004300"
"26","0.003000"
"27","0.002400"
"28","0.001600"
"29","0.001300"
"30","0.001200"
"31","0.000700"
"32","0.000400"
"33","0.000300"
"34","0.000300"
"35","0.000700"
"36","0.000200"
"37","0.000200"
"38","0.000000"
"39","0.000100"
"40","0.000100"
"41","0.000000"
"42","0.000400"
"43","0.000000"
"44","0.000000"
"45","0.000000"
"46","0.000100"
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
