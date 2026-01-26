import pandas as pd

# Set display option to show all columns
pd.set_option('display.max_columns', None)

def get_channel_means(df):
  channel_headings = ['Ch1', 'Ch2', 'Ch3', 'Ch4', 'Ch5', 'Ch6', 'Ch7', 'Ch8', 'Clear', 'NIR']
  df_mean = df.groupby("TCA_Channel")[channel_headings].mean()
  df_std = df.groupby("TCA_Channel")[channel_headings].std()
  return df_mean, df_std

def data_compare(df1, df2):
  df_diff = df1.select_dtypes(include=['number']) - df2.select_dtypes(include=['number'])
  df_perc1 = df_diff.div(df1)
  df_perc2 = df_diff.div(df2)
  # print(df1)
  # print(df_diff)
  print(df_perc1)
  print(df_perc2)

CYAN_1 = pd.read_csv('RGB_0_255_255_100_0_20250319_121316.csv')
CYAN_2 = pd.read_csv('RGB_0_255_255_100_0_20250319_121725.csv')
MAGENTA_1 = pd.read_csv('RGB_255_0_255_100_0_20250319_121247.csv')
MAGENTA_2 = pd.read_csv('RGB_255_0_255_100_0_20250319_121709.csv')
YELLOW_1 = pd.read_csv('RGB_255_255_0_100_0_20250319_121218.csv')
YELLOW_2 = pd.read_csv('RGB_255_255_0_100_0_20250319_121647.csv')
WHITE_1 = pd.read_csv('RGB_255_255_255_100_0_20250319_133252.csv')
WHITE_2 = pd.read_csv('RGB_255_255_255_100_0_20250319_133537.csv')

CYAN_1, std_CYAN_1 = get_channel_means(CYAN_1)
CYAN_2, std_CYAN_2 = get_channel_means(CYAN_2)
MAGENTA_1, std_MAGENTA_1 = get_channel_means(MAGENTA_1)
MAGENTA_2, std_MAGENTA_2 = get_channel_means(MAGENTA_2)
YELLOW_1, std_YELLOW_1 = get_channel_means(YELLOW_1)
YELLOW_2, std_YELLOW_2 = get_channel_means(YELLOW_2)
WHITE_1, std_WHITE_1 = get_channel_means(WHITE_1)
WHITE_2, std_WHITE_2 = get_channel_means(WHITE_2)

# print(std_WHITE_1)

# print('\n\n')
# print(std_WHITE_2)


print("CYAN COMPARISON")
data_compare(CYAN_1, CYAN_2)
print("MAGENTA COMPARISON")
data_compare(MAGENTA_1, MAGENTA_2)
print("YELLOW COMPARISON")
data_compare(YELLOW_1, YELLOW_2)
print("WHITE COMPARISON")
data_compare(WHITE_1, WHITE_2)





